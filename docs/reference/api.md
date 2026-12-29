# API Reference

> **Applies to**: v0.13.2 — the Acta kernel (window consumers like examples/acta_window.c call only this face plus their platform library) ([ADR-0097](../decisions/proposed/ADR-0097-the-acta-kernel.md); the legacy seven-abstraction API was removed by [ADR-0098](../decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md) and lives at tag `legacy-band-kernel-2026-12-28`).
>
> The whole public face is one header — [acta.h](../../include/planex/acta.h) — ~50 functions, zero external dependencies, C17. Every function belongs to a law group, marked `[L1]..[L8]` in the header. This page documents them in that order.

---

## Types and constants

| Type | Meaning |
|------|---------|
| `acta_seq` / `acta_tick` | The logical instant (`long long`). An entry's identity IS its tick — there is no other causal clock (L1). |
| `acta_actor` | `ACTA_HUMAN` or `ACTA_MACHINE` — who is responsible for an act. |
| `acta_entry` | One act: `seq`, `kind`, canonical-JSON `payload`, `just[]`/`njust` justification pointers, `actor`, `wall_ms` (display-only, never dumped), `meta` (typed header for machine machinery). |
| `acta_meta` | The typed header: `machine`, `on` (a presentation path), `from`/`to` (transition states). |
| `acta_trace` | The frame repair readout (L4): `from`/`to` ticks, `nodes/added/removed/changed/depth/sampled`. |
| `acta_constants` | The cited physics (L8): cycle 70 ms, perceptual 100 ms, motor 70 ms, attention 7000 ms, WM 4 chunks (Cowan 2001), 10 bits/s (Zheng & Meister 2025). The instance is `ACTA_CONSTANTS`. |
| `acta_lod` | The frame-budget ladder: `ACTA_LOD_STALE / SKELETAL / REDUCED / FULL`. |

Opaque handles: `acta` (the ledger), `acta_behavior`, `acta_node`, `acta_interactor`, `acta_protocol`. An acta owns everything created through it; `acta_close` frees all.

---

## [L1] Tick — one time source

| Function | Signature | Notes |
|----------|-----------|-------|
| Now | `acta_tick acta_now(const acta *a)` | The cursor's tick. |
| Budget ladder | `acta_lod acta_budget_decide(double budget_ms, double cost_ms)` | Which LOD rung a frame earns; budgets derive from `ACTA_CONSTANTS`. |

## [L2] The acta — ledger, cursor, fold

| Function | Signature | Notes |
|----------|-----------|-------|
| Open | `acta *acta_open(const char *name)` | The ledger handle; `name` is the root node's name. |
| Close | `void acta_close(acta *a)` | Frees the acta and everything it owns. |
| **Commit** | `acta_seq acta_commit(acta *a, const char *kind, const char *payload_json, const acta_seq *just, int njust, acta_actor who, const acta_meta *meta)` | **The single mutation gate.** Appends one act; returns its seq (= its tick), 0 on rejection. Justifications are backward-only (cite visible history, `1..cursor`); a new act after undo truncates the unconfirmed tail. |
| Now / head / len | `acta_now`, `acta_head`, `acta_len` | The cursor and visible-prefix count. |
| Read one | `const acta_entry *acta_at(const acta *a, acta_seq s)` | NULL outside the visible prefix. |
| **Fold** | `void acta_fold(const acta *a, acta_fold_fn fn, void *acc)` | State ≡ fold: walks the visible prefix in order, `fn(acc, entry)`. |
| Why-chain | `size_t acta_why(const acta *a, acta_seq s, acta_seq *chain, size_t max)` | Walks the primary justification thread backwards; returns the chain length. |
| Undo / redo | `acta_seq acta_undo(acta *a)` / `acta_redo(acta *a)` | Cursor motions; return the new cursor (0 at the boundary). Machine phases and promises fold back with them. |
| Can-undo / can-redo | `bool acta_can_undo(const acta *a)` / `acta_can_redo` | Boundary probes. |
| Dump | `const char *acta_dump(acta *a)` | The canonical one-line-per-entry text (deterministic; `wall_ms` excluded by contract). After compaction: one `acta.compact` line for the folded prefix. |
| **Compact** | `acta_seq acta_compact(acta *a, size_t keep, const char *checkpoint_json, char **archive_out)` | **Law 2's memory management (ADR-0100).** Folds the confirmed prefix `[1..head-keep]` into ONE epoch marker. Seqs never renumber; the caller's checkpoint rides the marker; the folded segment's canonical dump is handed to the caller (free it) or explicitly declined (the FNV rides the marker either way). Returns the floor, 0 (window not full), or -1 (precondition: `cursor != head`, a machine's last transition inside the window, or a promise that would fold split or while open — ADR-0104: lifecycles fold whole). |
| Floor | `acta_seq acta_floor(const acta *a)` | The compaction floor (0 = never compacted); `acta_undo` stops there. |
| **Checkpoint** | `char *acta_checkpoint(const acta *a)` | **Law 2's certified fold (ADR-0107).** The kernel-visible state digest: canonical JSON — registered machines' current states, registered protocols' name/identity/openness rows, the cursor. Alphabetical, no fold field; a pure function of the visible state (nothing cached). Caller frees. |
| Compact (certified) | `acta_seq acta_compact_k(acta *a, size_t keep, char **archive_out)` | Compaction whose checkpoint is the kernel digest — the same fold, the same archive, with a checkpoint the kernel can vouch for. |
| Checkpoint recorded | `const char *acta_checkpoint_recorded(const acta *a)` | The epoch marker's checkpoint text (borrowed; NULL when never compacted or declined). A caller-supplied text comes back verbatim — recorded, not vouched for. |
| Certified | `bool acta_checkpoint_certified(const acta *a)` | Recompute vs. record: true right after `acta_compact_k` (the compaction law, checked); false once the session commits past the fold (the claim expired); re-true on undo back to the folded cursor. |
| **Restore** | `long acta_restore(acta *a, const char *archive_text)` | **Law 2's persistence half (ADR-0103).** Replays canonical dump lines (stitch compaction's segments in order; add the dump's live tail after any epoch line) into the session THROUGH the single gate — restored entries are real entries: auditable, undoable, re-dumpable. The typed header is rebuilt from the payload (the writers' inverse table), so machine folds land where the original's did. Refuses — atomically, nothing applied — a first seq ≠ head+1, a tick ≠ seq (L1), an epoch line, a malformed line, or a future-citing justification; requires the confirmed present. Returns the count restored, or -1. After restore: `dump . restore = identity`. Does not rebuild projections, mounts, or protocol handles (re-derive; the folds are intact). |

## [L3] Behavior — time-varying state

| Function | Signature | Notes |
|----------|-----------|-------|
| New | `acta_behavior *acta_behavior_new(acta *a, const char *name, double (*fn)(void *ctx, acta_tick t), void *ctx)` | A pure function of the tick. |
| Sample | `double acta_behavior_sample(const acta_behavior *b)` | Sample DURING the frame build; same tick ⇒ same value. Writes no entry. |
| Commit | `acta_seq acta_behavior_commit(acta_behavior *b, double value)` | Promotes a sampled value to history — the only way a behavior becomes an act. |

## [L4] Trace — the repair readout

| Function | Signature | Notes |
|----------|-----------|-------|
| Last trace | `const acta_trace *acta_trace_last(const acta *a)` | The most recent frame's readout (`NULL` before the first frame): `{from,to,nodes,added,removed,changed,depth,sampled}` + **the damage box** `{damage_x/y/w/h, has_damage}` (ADR-0106 — the bounding box of everything that owes ink; a changed node contributes both its old and new area; rectless nodes and zero-extent rects owe nothing). Ledger-first-class: the frame entry's payload embeds it (`"damage":[x,y,w,h]` or `null`). |

## [L5] Present — the typed tree, one serialization

| Function | Signature | Notes |
|----------|-----------|-------|
| Frame begin | `acta_node *acta_frame_begin(acta *a)` | Starts (or restarts) this frame's tree; resets the sample counter. |
| Child | `acta_node *acta_node_child(acta_node *parent, const char *role, const char *name)` | Appends a typed child; its path is `/root/name/...` (path-stable identity). |
| Content | `acta_node_text` / `acta_node_value` / `acta_node_rect` / `acta_node_flag` | Set the node's text, typed value, rectangle, or key/value flag. |
| Frame end | `acta_seq acta_frame_end(acta *a)` | Commits the `present.frame` entry: the canonical serialization + the repair readout. Every channel drains these bytes. The readout's diff base is CURSOR-SCOPED (ADR-0108): `trace.from` and the entry's `just` name the visible prefix's last frame — after an undo, `added/removed/changed` and the damage box describe the transition the ledger claims (a frame matching the visible baseline owes nothing); with no undo, byte-identical to the classic behavior. |
| Serialize | `const char *acta_serialize(const acta *a)` | The last frame's canonical JSON text. |
| Hit | `const acta_node *acta_hit(const acta *a, double x, double y)` | Typed hit-test: returns the node (with its path), not coordinates. |
| Path | `const char *acta_node_path(const acta_node *n)` | The node's stable identity string. |
| Raster | `acta_raster *acta_raster_new(int w, int h)` / `acta_raster_free` / `acta_raster_width` / `acta_raster_height` | The pixel channel (ADR-0099): a caller-owned software raster. |
| Render | `void acta_raster_render(const acta *a, acta_raster *r)` | Projects the LAST COMMITTED frame into the raster — the same node array `acta_serialize` walks (one tree, no second truth). The declared-visuals law: a rect fills (flag `bg`, default white), rect+text draws the 8x16 face (flag `fg`, default black), the canvas clears to the root's `bg`; containment matches `acta_hit`; tree order is paint order.  **ADR-0111**: text renders as UTF-8 — one codepoint per cell, the Latin-1 accented block synthesized (base + diacritic), unsupported codepoints one blank cell each (never a wrong letter, never a stall). |
| Pixel | `uint32_t acta_raster_pixel(const acta_raster *r, int x, int y)` | `0x00RRGGBB` read (tests, goldens); outside the raster reads the white default. |
| BMP | `int acta_raster_write_bmp(const acta_raster *r, const char *path)` | Byte-deterministic 24-bit BMP (bottom-up, padded rows, no timestamps). |
| **Region render** | `void acta_raster_render_region(const acta *a, acta_raster *r, int x, int y, int w, int h)` | **ADR-0106.** The same walk as the full render, every write (canvas clear included) clipped to `[x, y, x+w, y+h)`. The region law: inside the region, pixels identical to a full render; outside, untouched. The damage box is the natural region — the window consumer's pattern (L5.20): keep the old raster, region-render the damage, blit the damage. Bounds clip to the raster; an empty region repaints nothing. |
| Render (ladder) | `void acta_raster_render_lod(const acta *a, acta_raster *r, int x, int y, int w, int h, acta_lod lod)` | **ADR-0110: the frame-budget ladder, wired to the channel.** The region `[x,y,w,h]` (`w/h < 0` = whole canvas) rendered at the earned rung: FULL (the declared visuals), REDUCED (fills + a placeholder bar per text line), SKELETAL (bare fills), STALE (nothing — the caller keeps the last raster). Subtrees whose bounds miss the region are culled wholesale. The RUNG is the caller's measurement (`acta_budget_decide`); the kernel stays clock-free. |
| Walked | `int acta_raster_walked(const acta_raster *r)` | The frugality probe: nodes the last walk visited (a culled subtree's nodes are not). Observability for tests and profilers. |

## [L6] Act — typed commands, mounted machines

| Function | Signature | Notes |
|----------|-----------|-------|
| Interactor | `acta_interactor *acta_interactor_new(acta *a, const char *name, const char *initial_state, const acta_transition *table, int n)` | A behavior machine (transition table: on `event`, from `from`, append `entry_kind`, move to `to`). Its state is a FOLD of its transition entries — undo rolls it back. |
| Mount / unmount | `void acta_mount(acta *a, acta_interactor *m, const char *node_path)` / `acta_unmount` | The declared affordance: "this object offers this machine's behaviors". Many-to-many; both idempotent. |
| Dispatch | `acta_seq acta_dispatch(acta *a, acta_interactor *m, const char *event, const char *node_path)` | Feed an event at a path. No mount or no matching transition ⇒ 0, no entry; a match commits exactly one `{machine,on,from,to}` entry. |
| **Command** | `acta_seq acta_command(acta *a, const char *node_path, const char *command, double x, double y)` | A human act: one `act.command` entry `{on,command,x,y}` — a click is a command to a typed object, never a bare coordinate (Genera's law). |

## [L7] Protocol — machine promises

| Function | Signature | Notes |
|----------|-----------|-------|
| Open | `acta_protocol *acta_protocol_open(acta *a, const char *name, const char *expects)` | A machine-side promise: one `protocol.open` entry naming what it expects; open → complete/cancel. |
| **Adopt** | `acta_protocol *acta_protocol_adopt(acta *a, acta_seq open_seq)` | **ADR-0105.** Wrap a `protocol.open` entry that is already history in a live handle — the restored session's continuation path. The handle is a lens, not a store: `is_open`/`complete`/`cancel` and the compaction guard answer through the same folds a fresh handle's do. Refuses: invisible seqs, non-`protocol.open` kinds, folded lifecycles (the epoch answers as itself), and nameless opens. Adopting twice yields two lenses over one fold. |
| Complete | `acta_seq acta_protocol_complete(acta_protocol *p, const char *payload_json)` | Closes the promise; the completion's `just` = the open entry's seq — the closure pointer. Returns 0 if not visibly open. |
| Cancel | `acta_seq acta_protocol_cancel(acta_protocol *p, const char *reason)` | Closes without effect. |
| Is-open | `bool acta_protocol_is_open(const acta_protocol *p)` | Undo re-opens: the check is a fold over the visible prefix. |

## [L8] Constants — the cited physics

`ACTA_CONSTANTS` (see the types table) is the single place the coupling's physical parameters live; `acta_budget_decide` turns them into frame-budget decisions. Every value is anchored to a source in the header comment (Card, Moran & Newell 1983; Cowan 2001; Zheng & Meister 2025).

---

## [K1] World — objects on the single gate

| Function | Signature | Notes |
|----------|-----------|-------|
| Create | `acta_obj_id acta_world_create(acta *a, const char *type, const char *fields_json, acta_actor who)` | One `world.create` entry `{"id":N,"type":...,"fields":...}`; the id is **kernel-minted** (monotonic, never reused — undo and abort do not rewind the mint). Refused (0, no entry) when the type is not in the vocabulary. |
| Act | `acta_seq acta_world_act(acta *a, acta_obj_id id, const char *verb, const char *fields_json, acta_actor who)` | One `world.act` entry replacing the object's fields. Refused when absent in the visible present or the verb is not currently afforded (K4's law). |
| Erase | `acta_seq acta_world_erase(acta *a, acta_obj_id id, acta_actor who)` | One `world.erase` entry `{"id":N}` — the built-in verb, afforded iff the object is present. |
| Has | `bool acta_world_has(const acta *a, acta_obj_id id)` | The world is a fold over the visible prefix: every read is undo-correct and compaction-correct (the epoch carries the world snapshot in memory). |
| Type / Fields | `const char *acta_world_type(acta *a, acta_obj_id id)` / `const char *acta_world_fields(acta *a, acta_obj_id id)` | NULL if absent; kernel-owned scratch, valid until the next world query (the same discipline as `acta_dump`). |
| Stamp | `acta_seq acta_world_stamp(const acta *a, acta_obj_id id)` | The seq of the last world entry touching the object (0 if absent). |
| Each | `size_t acta_world_each(const acta *a, acta_obj_id *out, size_t max)` | The present ids, ascending; the count is returned (may exceed `max`). |

## [K2] Turn — the gesture as a transaction

| Function | Signature | Notes |
|----------|-----------|-------|
| Open | `acta_turn *acta_turn_open(acta *a, acta_actor who)` | The ONE turn a session may hold (NULL if one is already open). The base is the visible present's seq at open. |
| Status | `acta_turn_status_val acta_turn_status(const acta_turn *t)` | OPEN (buffering, nothing is history yet), CONFIRM (base validation refused; the actor decides), COMMITTED, ABORTED. |
| Read | `const char *acta_turn_read(acta_turn *t, acta_obj_id id)` | The PROVISIONAL fields (visible present + buffered acts); reading enters the read-set that commit must prove unchanged since the base. |
| Buffer | `acta_obj_id acta_turn_create(acta_turn *t, const char *type, const char *fields_json)` / `int acta_turn_act(acta_turn *t, acta_obj_id id, const char *verb, const char *fields_json)` / `int acta_turn_erase(acta_turn *t, acta_obj_id id)` | NO entry exists until commit (the dump does not move). Availability is checked against the PROVISIONAL state at buffer time (K4). |
| Get | `const char *acta_turn_get(acta_turn *t, acta_obj_id id)` | The provisional fields of one object (NULL if absent). |
| Commit | `int acta_turn_commit(acta_turn *t)` | Validates the read-set against the base (every read object present and last-touched at or before the base world), then appends the buffered acts through the single gate in order. 1 ok; 0 validation refused (CONFIRM, nothing applied, conflicts queryable); -1 bad state. The optimistic transaction — Harris, Marlow, Peyton Jones & Herlihy, PPoPP'05. |
| Force | `int acta_turn_force(acta_turn *t)` | The actor's visible override: commit despite the conflicts. |
| Conflicts | `size_t acta_turn_conflicts(const acta_turn *t, acta_obj_id *out, size_t max)` | Read-set members whose visible state differs from the base world. |
| Abort | `void acta_turn_abort(acta_turn *t)` | The turn never happened — the ledger is byte-identical, and the minted ids are never handed out again. |

## [K3] Settlement — derives, tracked dependencies

| Function | Signature | Notes |
|----------|-----------|-------|
| Reader | `const char *acta_read_fields(...)` / `bool acta_read_has(...)` / `acta_seq acta_read_stamp(...)` / `size_t acta_read_each(...)` / `double acta_read_derive(...)` | The tracked reader (`acta_read *r`): every read is recorded as a dependency (object → stamp, the membership stamp, derive → value stamp). Values read through one reader are borrowed until its next call. |
| Register | `acta_derive *acta_derive_new(acta *a, const char *name, acta_derive_fn fn, void *ctx)` | `fn` must be pure over what it reads through `r` (no commits, no turns — reading is all settlement gives it). One name, one value. |
| Settle | `size_t acta_settle(acta *a)` | Recomputes exactly the dirty, against the PRESENTED world (visible present + the open turn's buffered acts), each AT MOST ONCE per settle, dependencies first. A dependency cycle refuses: the members read NaN until their inputs change. Returns the count evaluated. |
| Value / Dirty / Error | `double acta_derive_value(const acta *a, const char *name)` / `bool acta_derive_dirty(...)` / `bool acta_derive_error(...)` | NaN when unknown or in error. `acta_frame_end` settles FIRST — present after settle is the law (the frame carries settled values by construction). |

## [K4] Vocabulary — the gate's affordance check

| Function | Signature | Notes |
|----------|-----------|-------|
| Define | `void acta_vocab_define(acta *a, const acta_type_def *def)` | Binds a type to its verb table (`acta_verb {verb, afforded}`); redefinition replaces. The table is borrowed, not copied — it must outlive the session. |
| Affordances | `size_t acta_affordances(const acta *a, acta_obj_id id, const char **out, size_t max)` | The verbs afforded NOW — a function of the object's current fields, read from the same fold (no second store anywhere). |
| Turn's list | `size_t acta_turn_affordances(const acta_turn *t, acta_obj_id id, const char **out, size_t max)` | The same list against the turn's PROVISIONAL world — what the turn may do next. |

---

## Ownership and threading

- An `acta` owns every behavior, interactor, protocol, node tree, and entry created through it. `acta_close` frees all of it; nothing else needs freeing.
- Single-threaded by contract (same as every predecessor kernel in this repo).
- Determinism: identical call scripts produce byte-identical `acta_dump` output (the battery's master law); `wall_ms` is display metadata and never enters the dump.

## Verification surface

- `make test_acta` — the 144-law battery, one law per claim.
- `make check-examples` — the stdout tours (canonical + pixel + world) vs their committed goldens; the window tours run in CI on their platforms.
- The mutation baseline (`scripts/mutation_baseline.sh`) must stay 17/17 killed (M16/M17 joined at ADR-0114).
