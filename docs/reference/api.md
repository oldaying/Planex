# API Reference

> **Applies to**: v0.28.1 — the world kernel (window consumers like examples/world_window.c call only this face plus their platform library) ([ADR-0097](../decisions/proposed/ADR-0097-the-acta-kernel.md); the legacy seven-abstraction API was removed by [ADR-0098](../decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md) and lives at tag `legacy-band-kernel-2026-12-28`).
>
> The whole public face is one header — [world.h](../../include/planex/world.h) — ~106 public functions, zero external dependencies, C17. Every function belongs to a law group, marked `[L1]..[L8]` in the header. This page documents them in that order.

---

## Types and constants

| Type | Meaning |
|------|---------|
| `world_seq` / `world_tick` | The logical instant (`long long`). An entry's identity IS its tick — there is no other causal clock (L1). |
| `world_actor` | `WORLD_HUMAN` or `WORLD_MACHINE` — who is responsible for an act. |
| `world_entry` | One act: `seq`, `kind`, canonical-JSON `payload`, `just[]`/`njust` justification pointers, `actor`, `wall_ms` (display-only, never dumped), `meta` (typed header for machine machinery). |
| `world_meta` | The typed header: `machine`, `on` (a presentation path), `from`/`to` (transition states). |
| `world_trace` | The frame repair readout (L4): `from`/`to` ticks, `nodes/added/removed/changed/depth/sampled`. |
| `world_constants` | The cited physics (L8): cycle 70 ms, perceptual 100 ms, motor 70 ms, attention 7000 ms, WM 4 chunks (Cowan 2001), 10 bits/s (Zheng & Meister 2025). The instance is `WORLD_CONSTANTS`. |
| `world_lod` | The frame-budget ladder: `WORLD_LOD_STALE / SKELETAL / REDUCED / FULL`. |

Opaque handles: `world` (the ledger), `world_behavior`, `world_node`, `world_interactor`, `world_protocol`. A world owns everything created through it; `world_close` frees all.

---

## [L1] Tick — one time source

| Function | Signature | Notes |
|----------|-----------|-------|
| Now | `world_tick world_now(const world *a)` | The cursor's tick. |
| Budget ladder | `world_lod world_budget_decide(double budget_ms, double cost_ms)` | Which LOD rung a frame earns; budgets derive from `WORLD_CONSTANTS`. |

## [L2] The world — ledger, cursor, fold

| Function | Signature | Notes |
|----------|-----------|-------|
| Open | `world *world_open(const char *name)` | The ledger handle; `name` is the root node's name. |
| Close | `void world_close(world *a)` | Frees the world and everything it owns. |
| **Commit** | `world_seq world_commit(world *a, const char *kind, const char *payload_json, const world_seq *just, int njust, world_actor who, const world_meta *meta)` | **The single mutation gate.** Appends one act; returns its seq (= its tick), 0 on rejection. Justifications are backward-only (cite visible history, `1..cursor`); a new act after undo truncates the unconfirmed tail. |
| Now / head / len | `world_tick world_now(const world *a)` / `world_seq world_head(const world *a)` / `size_t world_len(const world *a)` | The cursor's seq and the visible present's last entry (`world_head` equals `world_now`; the undone tail is reachable only by redo), and the visible entry count. |
| Read one | `const world_entry *world_at(const world *a, world_seq s)` | NULL outside the visible prefix. |
| **Fold** | `void world_fold(const world *a, world_fold_fn fn, void *acc)` | State ≡ fold: walks the visible prefix in order, `fn(acc, entry)`. |
| Why-chain | `size_t world_why(const world *a, world_seq s, world_seq *chain, size_t max)` | Walks the primary justification thread backwards; returns the chain length. |
| Undo / redo | `world_seq world_undo(world *a)` / `world_redo(world *a)` | Cursor motions; return the new cursor (0 at the boundary). Machine phases and promises fold back with them. |
| Can-undo / can-redo | `bool world_can_undo(const world *a)` / `bool world_can_redo(const world *a)` | Boundary probes. |
| Dump | `const char *world_dump(world *a)` | The canonical one-line-per-entry text (deterministic; `wall_ms` excluded by contract). After compaction: one `world.epoch` line for the folded prefix. |
| **Compact** | `world_seq world_compact(world *a, size_t keep, const char *checkpoint_json, char **archive_out)` | **Law 2's memory management (ADR-0100).** Folds the confirmed prefix `[1..head-keep]` into ONE epoch marker. Seqs never renumber; the caller's checkpoint rides the marker; the folded segment's canonical dump is handed to the caller (free it) or explicitly declined (the FNV rides the marker either way). Returns the floor, 0 (window not full), or -1 (precondition: `cursor != head`, a machine's last transition inside the window, or a promise that would fold split or while open — ADR-0104: lifecycles fold whole). |
| Floor | `world_seq world_floor(const world *a)` | The compaction floor (0 = never compacted); `world_undo` stops there. |
| **Checkpoint** | `char *world_checkpoint(const world *a)` | **Law 2's certified fold (ADR-0107).** The kernel-visible state digest: canonical JSON — registered machines' current states, registered protocols' name/identity/openness rows, the cursor. Alphabetical, no fold field; a pure function of the visible state (nothing cached). Caller frees. |
| Compact (certified) | `world_seq world_compact_k(world *a, size_t keep, char **archive_out)` | Compaction whose checkpoint is the kernel digest — the same fold, the same archive, with a checkpoint the kernel can vouch for. |
| Checkpoint recorded | `const char *world_checkpoint_recorded(const world *a)` | The epoch marker's checkpoint text (borrowed; NULL when never compacted or declined). A caller-supplied text comes back verbatim — recorded, not vouched for. |
| Certified | `bool world_checkpoint_certified(const world *a)` | Recompute vs. record: true right after `world_compact_k` (the compaction law, checked); false once the session commits past the fold (the claim expired); re-true on undo back to the folded cursor. |
| **Restore** | `long world_restore(world *a, const char *archive_text)` | **Law 2's persistence half (ADR-0103).** Replays canonical dump lines (stitch compaction's segments in order; add the dump's live tail after any epoch line) into the session THROUGH the single gate — restored entries are real entries: auditable, undoable, re-dumpable. The typed header is rebuilt from the payload (the writers' inverse table), so machine folds land where the original's did. Refuses — atomically, nothing applied — a first seq ≠ head+1, a tick ≠ seq (L1), an epoch line, a malformed line, or a future-citing justification; requires the confirmed present. Returns the count restored, or -1. After restore: `dump . restore = identity`. Does not rebuild projections, mounts, or protocol handles (re-derive; the folds are intact). |

## [L3] Behavior — time-varying state

| Function | Signature | Notes |
|----------|-----------|-------|
| New | `world_behavior *world_behavior_new(world *a, const char *name, double (*fn)(void *ctx, world_tick t), void *ctx)` | A pure function of the tick. |
| Sample | `double world_behavior_sample(const world_behavior *b)` | Sample DURING the frame build; same tick ⇒ same value. Writes no entry. |
| Commit | `world_seq world_behavior_commit(world_behavior *b, double value)` | Promotes a sampled value to history — the only way a behavior becomes an act. |

## [L4] Trace — the repair readout

| Function | Signature | Notes |
|----------|-----------|-------|
| Last trace | `const world_trace *world_trace_last(const world *a)` | The most recent frame's readout (`NULL` before the first frame): `{from,to,nodes,added,removed,changed,depth,sampled}` + **the damage box** `{damage_x/y/w/h, has_damage}` (ADR-0106 — the bounding box of everything that owes ink; a changed node contributes both its old and new area; rectless nodes and zero-extent rects owe nothing). Ledger-first-class: the frame entry's payload embeds it (`"damage":[x,y,w,h]` or `null`). |

## [L5] Present — the typed tree, one serialization

| Function | Signature | Notes |
|----------|-----------|-------|
| Frame begin | `world_node *world_frame_begin(world *a)` | Starts (or restarts) this frame's tree; resets the sample counter. |
| Child | `world_node *world_node_child(world_node *parent, const char *role, const char *name)` | Appends a typed child; its path is `/root/name/...` (path-stable identity). |
| Content | `void world_node_text(world_node *n, const char *text)` / `void world_node_value(world_node *n, double value)` / `void world_node_rect(world_node *n, double x, double y, double w, double h)` / `void world_node_flag(world_node *n, const char *key, const char *value)` | Set the node's text, typed value, rectangle, or key/value flag. |
| Frame end | `world_seq world_frame_end(world *a)` | Commits the `present.frame` entry: the canonical serialization + the repair readout. Every channel drains these bytes. The readout's diff base is CURSOR-SCOPED (ADR-0108): `trace.from` and the entry's `just` name the visible prefix's last frame — after an undo, `added/removed/changed` and the damage box describe the transition the ledger claims (a frame matching the visible baseline owes nothing); with no undo, byte-identical to the classic behavior. |
| Serialize | `const char *world_serialize(const world *a)` | The last frame's canonical JSON text. |
| Hit | `const world_node *world_hit(const world *a, double x, double y)` | Typed hit-test: returns the node (with its path), not coordinates. |
| Path | `const char *world_node_path(const world_node *n)` | The node's stable identity string. |
| Raster | `world_raster *world_raster_new(int w, int h)` / `world_raster *world_raster_new_scaled(int w, int h, int num, int den)` / `void world_raster_free(world_raster *r)` / `int world_raster_width(const world_raster *r)` / `int world_raster_height(const world_raster *r)` / `void world_raster_scale(const world_raster *r, int *num, int *den)` | The pixel channel (ADR-0099): a caller-owned software raster. **ADR-0125**: the raster at an explicit scale — pixels are DEVICE, the tree's geometry stays LOGICAL, every edge maps by `ceil(edge*s)` (the containment law scaled; `num/den` both positive or the construction refuses; a 1/1 scaled raster is the classic byte for byte; adjacent logical rects paint abutting device ranges at any scale; a 0.5-logical line at 2x is one device pixel, a 1.0 is two; at an integer scale with integer logical geometry the render is the 1:1 render's block replication). `world_hit` and the damage box stay LOGICAL — the consumer maps the box by ×s and one device pixel of slack. |
| Render | `void world_raster_render(const world *a, world_raster *r)` | Projects the LAST COMMITTED frame into the raster — the same node array `world_serialize` walks (one tree, no second truth). The declared-visuals law: a rect fills (flag `bg`, default white), rect+text draws the 8x16 face (flag `fg`, default black), the canvas clears to the root's `bg`; containment matches `world_hit`; tree order is paint order.  **ADR-0111**: text renders as UTF-8 — one codepoint per cell, the Latin-1 accented block synthesized (base + diacritic), unsupported codepoints one blank cell each (never a wrong letter, never a stall). |
| Pixel | `uint32_t world_raster_pixel(const world_raster *r, int x, int y)` | `0x00RRGGBB` read (tests, goldens); outside the raster reads the white default. |
| BMP | `int world_raster_write_bmp(const world_raster *r, const char *path)` | Byte-deterministic 24-bit BMP (bottom-up, padded rows, no timestamps). |
| **Region render** | `void world_raster_render_region(const world *a, world_raster *r, int x, int y, int w, int h)` | **ADR-0106.** The same walk as the full render, every write (canvas clear included) clipped to `[x, y, x+w, y+h)`. The region law: inside the region, pixels identical to a full render; outside, untouched. The damage box is the natural region — the window consumer's pattern (L5.20): keep the old raster, region-render the damage, blit the damage. Bounds clip to the raster; an empty region repaints nothing. |
| Render (ladder) | `void world_raster_render_lod(const world *a, world_raster *r, int x, int y, int w, int h, world_lod lod)` | **ADR-0110: the frame-budget ladder, wired to the channel.** The region `[x,y,w,h]` (`w/h < 0` = whole canvas) rendered at the earned rung: FULL (the declared visuals), REDUCED (fills + a placeholder bar per text line), SKELETAL (bare fills), STALE (nothing — the caller keeps the last raster). Subtrees whose bounds miss the region are culled wholesale. The RUNG is the caller's measurement (`world_budget_decide`); the kernel stays clock-free. |
| Walked | `int world_raster_walked(const world_raster *r)` | The frugality probe: nodes the last walk visited (a culled subtree's nodes are not). Observability for tests and profilers. |

## [L5] The semantics channel — the non-visual half (ADR-0123)

One tree, every channel: the display channel above has its non-visual twin — a **snapshot** of the last committed frame derived on demand, the **change stream** as law 4's readout expressed in paths, and the **affordance query** on a snapshot row. A projection like the raster: no entry, no store, no cost until asked.

| Function | Signature | Notes |
|----------|-----------|-------|
| Snapshot | `world_sem *world_semantics(const world *a)` | One `world_sem_node` per node the last committed frame shows, in tree order (ghost nodes left the frame already): path, role, name, text, value, rect, the object binding, the parent index. Caller owns the snapshot. NULL before the first frame or on allocation failure — either way the world is byte-identical. |
| Free | `void world_sem_free(world_sem *s)` | Frees the snapshot and every string it owns. |
| Count / at | `size_t world_sem_count(const world_sem *s)` / `const world_sem_node *world_sem_at(const world_sem *s, size_t i)` | The row count and one row (NULL out of range). |
| Serialize | `const char *world_sem_serialize(world_sem *s)` | One JSON line per row — deterministic bytes for goldens and diffs. The call builds into the snapshot's own buffer: valid until its next serialize call or its free; a rebuild is byte-identical. NULL on allocation failure (the rows intact). |
| Changes | `size_t world_sem_changes(const world *a, world_sem_change *out, size_t max)` | **The readout in paths**: the same pair of frame tables law 4's readout was computed against, diffed — the added/removed/changed counts equal `world_trace_last`'s by law. A base table that is gone (compaction folded it, undo truncated it) reads an EMPTY stream — the A8 residual, pinned. Paths are kernel-owned copies, borrowed until the next call on this world. Returns the total count (may exceed max). |
| Actions | `size_t world_sem_actions(const world *a, const world_sem_node *n, const char **out, size_t max)` | What the row's object affords NOW — exactly `world_affordances(object)` for an object row, 0 for a plain one (K4's fold, never a copy). |

The state vocabulary is CLOSED: `WORLD_STATE_CHECKED`…`WORLD_STATE_PRESSED` (ten states) — a node flag whose KEY is in the list sets its bit (the value is not interpreted); every other flag stays a flag. The name is the `"label"` flag when present, else the text. The platform mapping (role → platform role, state → platform state) is consumer data — the adapter's tables, not kernel state.: nodes the last walk visited (a culled subtree's nodes are not). Observability for tests and profilers. |

## [L5] The text positions — the grapheme half (ADR-0126)

The kernel's canonical text unit is the **extended grapheme cluster** (UAX #29, Unicode 16.0.0): the caret, the selection, and an input method's composing region move by CLUSTER, not by codepoint. The address is the UTF-8 **byte offset**; every function here is pure — no world, no allocation, no state (it reads the bytes and answers). The conformance target is the official `GraphemeBreakTest.txt` itself (committed at tests/fixtures/), walked by the battery's L5.61–L5.63 on every line.

| Function | Signature | Notes |
|----------|-----------|-------|
| Next cluster | `size_t world_text_cluster_next(const char *utf8, size_t len, size_t pos)` | The next cluster boundary STRICTLY AFTER `pos` (`len` itself if none). `pos` need not be a boundary — the walk degrades forward, byte by byte for invalid bytes: one byte, one cluster, never a stall. |
| Prev cluster | `size_t world_text_cluster_prev(const char *utf8, size_t len, size_t pos)` | The last boundary STRICTLY BEFORE `pos` (0 if none). `pos > len` clamps to `len`. |
| Is boundary | `bool world_text_is_boundary(const char *utf8, size_t len, size_t pos)` | The boundary decision at `pos`. 0 and `len` are boundaries (GB1/GB2); a position that splits a CODEPOINT never is; `pos > len` or `utf8 == NULL` answer false. |
| Unicode version | `const char *world_text_unicode_version(void)` | The version of the embedded grapheme-break data (`"16.0.0"` at landing) — the kernel's claim about its own table, pinned against the fixture's own header so a data refresh cannot land silently. |

The property tables are GENERATED from the Unicode data (the UCD sources committed at tests/fixtures/ for provenance; regenerated by `scripts/gen_textpos_table.py`): the Grapheme_Cluster_Break properties, Extended_Pictographic (emoji-data), and — for the aksara conjunct rule GB9c — the InCB values DERIVED per UAX #44 (Unicode 16.0.0 ships no InCB data file of its own). The glyph SHAPING half is the injected engine's (the next leg); the positions are the kernel's because every channel — pixels, semantics, the composition — must agree on where the boundaries are.

## [L5] The text engine contract — the shaping half (ADR-0127)

The glyphs are the CONSUMER's: an injected `world_text_engine` attaches to a caller-owned raster (`world_raster_set_engine`), never to the world — a law pins the dump byte-identical with an engine attached. The kernel links nothing: it owns the pen (26.6 device pixels, accumulating), the line splitting (LF is the kernel's layout — HarfBuzz's own scope statement), the clip (ink belongs to the node that declares the text), the blend (one integer formula), and the built-in 8x16 face as the total fallback — an absent, refusing, or fontless engine renders the built-in face's pixels byte-identically, and a detach leaves no residue.

| Item | Declaration | Notes |
|------|-------------|-------|
| The contract | `world_text_engine` (struct) | `font_for` (one font per node text; NULL = built-in), `shape` (one line run into `world_glyph`s — id, ink-box origin 26.6, w/h, advance 26.6; `consumed` chunks long runs), `metrics` (optional; line height, default the size), `rasterize` (fill the glyph's a8 alpha at its subpixel phase). All geometry is 26.6 DEVICE pixels; the size handed down is `(16<<6)*num/den` — the cell height through the raster's scale. |
| The glyph | `world_glyph` (struct) | One shaped glyph: the engine's own handle, the ink box's origin (26.6) and extent (whole px), the pen advance (26.6). |
| The metrics | `world_font_metrics` (struct) | `line_height_26_6` steps the line; the default is the size itself. |
| Attach | `int world_raster_set_engine(world_raster *r, const world_text_engine *e)` | 0 attached, -1 refused (an unrepresentable size at this scale, or the scratch allocation — either way the raster keeps the built-in face and the query answers NULL). Detach (NULL) frees the derived scratch — zeroed at attach, disposable, no residue. |
| Query | `const world_text_engine *world_raster_engine(const world_raster *r)` | The attached engine; NULL = the built-in face (also the refused-attach answer). |

The blend is one formula — `c = (fg·a + old·(255−a))/255`, integer floor — pinned by hand at a=0/128/255. An ink box past `WORLD_ENGINE_INK_MAX` (256px) draws no ink: the channel's own refusal. A run past `WORLD_ENGINE_GLYPHS_MAX` (512) shapes in chunks at the consumed boundary — the shaping-context break is the contract's stated approximation. A lying engine (a count past the cap, a byte claim past the run) reads the kernel's zeroed scratch: dead glyphs, total walk — a law pins it.

## [L6] Act — typed commands, mounted machines

| Function | Signature | Notes |
|----------|-----------|-------|
| Interactor | `world_interactor *world_interactor_new(world *a, const char *name, const char *initial_state, const world_transition *table, int n)` | A behavior machine (transition table: on `event`, from `from`, append `entry_kind`, move to `to`). Its state is a FOLD of its transition entries — undo rolls it back. |
| Mount / unmount | `void world_mount(world *a, world_interactor *m, const char *node_path)` / `void world_unmount(world *a, world_interactor *m, const char *node_path)` | The declared affordance: "this object offers this machine's behaviors". Many-to-many; both idempotent. |
| Dispatch | `world_seq world_dispatch(world *a, world_interactor *m, const char *event, const char *node_path)` | Feed an event at a path. No mount or no matching transition ⇒ 0, no entry; a match commits exactly one `{machine,on,from,to}` entry. |
| **Command** | `world_seq world_command(world *a, const char *node_path, const char *command, double x, double y)` | A human act: one `act.command` entry `{on,command,x,y}` — a click is a command to a typed object, never a bare coordinate (Genera's law). |

## [L7] Protocol — machine promises

| Function | Signature | Notes |
|----------|-----------|-------|
| Open | `world_protocol *world_protocol_open(world *a, const char *name, const char *expects)` | A machine-side promise: one `protocol.open` entry naming what it expects; open → complete/cancel. |
| **Adopt** | `world_protocol *world_protocol_adopt(world *a, world_seq open_seq)` | **ADR-0105.** Wrap a `protocol.open` entry that is already history in a live handle — the restored session's continuation path. The handle is a lens, not a store: `is_open`/`complete`/`cancel` and the compaction guard answer through the same folds a fresh handle's do. Refuses: invisible seqs, non-`protocol.open` kinds, folded lifecycles (the epoch answers as itself), and nameless opens. Adopting twice yields two lenses over one fold. |
| Complete | `world_seq world_protocol_complete(world_protocol *p, const char *payload_json)` | Closes the promise; the completion's `just` = the open entry's seq — the closure pointer. Returns 0 if not visibly open. |
| Cancel | `world_seq world_protocol_cancel(world_protocol *p, const char *reason)` | Closes without effect. |
| Is-open | `bool world_protocol_is_open(const world_protocol *p)` | Undo re-opens: the check is a fold over the visible prefix. |

## [L8] Constants — the cited physics

`WORLD_CONSTANTS` (see the types table) is the single place the coupling's physical parameters live; `world_budget_decide` turns them into frame-budget decisions. Every value is anchored to a source in the header comment (Card, Moran & Newell 1983; Cowan 2001; Zheng & Meister 2025).

---

## [K1] World — objects on the single gate

| Function | Signature | Notes |
|----------|-----------|-------|
| Create | `world_obj_id world_create(world *a, const char *type, const char *fields_json, world_actor who)` | One `world.create` entry `{"id":N,"type":...,"fields":...}`; the id is **kernel-minted** (monotonic, never reused — undo and abort do not rewind the mint). Refused (0, no entry) when the type is not in the vocabulary. |
| Act | `world_seq world_act(world *a, world_obj_id id, const char *verb, const char *fields_json, world_actor who)` | One `world.act` entry replacing the object's fields. Refused when absent in the visible present or the verb is not currently afforded (K4's law). |
| Erase | `world_seq world_erase(world *a, world_obj_id id, world_actor who)` | One `world.erase` entry `{"id":N}` — the built-in verb, afforded iff the object is present. |
| Has | `bool world_has(const world *a, world_obj_id id)` | The world is a fold over the visible prefix: every read is undo-correct and compaction-correct (the epoch carries the world snapshot in memory). |
| Type / Fields | `const char *world_type(world *a, world_obj_id id)` / `const char *world_fields(world *a, world_obj_id id)` | NULL if absent; kernel-owned scratch, valid until the next world query (the same discipline as `world_dump`). |
| Stamp | `world_seq world_stamp(const world *a, world_obj_id id)` | The seq of the last world entry touching the object (0 if absent). |
| Each | `size_t world_each(const world *a, world_obj_id *out, size_t max)` | The present ids, ascending; the count is returned (may exceed `max`). |

## [K2] Turn — the gesture as a transaction

| Function | Signature | Notes |
|----------|-----------|-------|
| Open | `world_turn *world_turn_open(world *a, world_actor who)` | The ONE turn a session may hold (NULL if one is already open). The base is the visible present's seq at open. |
| Status | `world_turn_status_val world_turn_status(const world_turn *t)` | OPEN (buffering, nothing is history yet), CONFIRM (base validation refused; the actor decides), COMMITTED, ABORTED. |
| Read | `const char *world_turn_read(world_turn *t, world_obj_id id)` | The PROVISIONAL fields (visible present + buffered acts); reading enters the read-set that commit must prove unchanged since the base. |
| Buffer | `world_obj_id world_turn_create(world_turn *t, const char *type, const char *fields_json)` / `int world_turn_act(world_turn *t, world_obj_id id, const char *verb, const char *fields_json)` / `int world_turn_erase(world_turn *t, world_obj_id id)` | NO entry exists until commit (the dump does not move). Availability is checked against the PROVISIONAL state at buffer time (K4). |
| **Stage** | `int world_turn_stage(world_turn *t, world_obj_id id, const char *verb, const char *fields_json)` | **ADR-0124: composition as a turn.** A provisional replacement of ONE object's fields — an input method's preedit, staged keystroke by keystroke: re-staging the same object REPLACES (one object, one provisional state); at commit exactly ONE `world.act` (one undo step — the preedit never touches the undo stack); the mixed forms refuse (a staged write and a buffered act on one object cannot share a turn); availability against the PROVISIONAL state at stage time. The kernel provides the two ends (commit, abort) and refuses to know the input method exists. |
| Get | `const char *world_turn_get(world_turn *t, world_obj_id id)` | The provisional fields of one object (NULL if absent). |
| Commit | `int world_turn_commit(world_turn *t)` | Validates the read-set against the base (every read object present and last-touched at or before the base world), then appends the buffered acts through the single gate in order. 1 ok; 0 validation refused (CONFIRM, nothing applied, conflicts queryable); -1 bad state. The optimistic transaction — Harris, Marlow, Peyton Jones & Herlihy, PPoPP'05. |
| Force | `int world_turn_force(world_turn *t)` | The actor's visible override: commit despite the conflicts. |
| Conflicts | `size_t world_turn_conflicts(const world_turn *t, world_obj_id *out, size_t max)` | Read-set members whose visible state differs from the base world. |
| Abort | `void world_turn_abort(world_turn *t)` | The turn never happened — the ledger is byte-identical, and the minted ids are never handed out again. |

## [K3] Settlement — derives, tracked dependencies

| Function | Signature | Notes |
|----------|-----------|-------|
| Reader | `const char *world_read_fields(...)` / `bool world_read_has(...)` / `world_seq world_read_stamp(...)` / `size_t world_read_each(...)` / `double world_read_derive(...)` | The tracked reader (`world_read *r`): every read is recorded as a dependency (object → stamp, the membership stamp, derive → value stamp). Values read through one reader are borrowed until its next call. |
| Register | `world_derive *world_derive_new(world *a, const char *name, world_derive_fn fn, void *ctx)` | `fn` must be pure over what it reads through `r` (no commits, no turns — reading is all settlement gives it). One name, one value. |
| Settle | `size_t world_settle(world *a)` | Recomputes exactly the dirty, against the PRESENTED world (visible present + the open turn's buffered acts), each AT MOST ONCE per settle, dependencies first. A dependency cycle refuses: the members read NaN until their inputs change. Returns the count evaluated. |
| Value / Dirty / Error | `double world_derive_value(const world *a, const char *name)` / `bool world_derive_dirty(...)` / `bool world_derive_error(...)` | NaN when unknown or in error. `world_frame_end` settles FIRST — present after settle is the law (the frame carries settled values by construction). |

## [K5] Projection — the world presents itself (ADR-0117)

| Function | Signature | Notes |
|----------|-----------|-------|
| Bind | `world_node *world_node_object(world_node *parent, world_obj_id id)` | Binds a frame node to an object: the node's identity becomes the id (role "object", the id as the name — path-stable). The binding may be declared before the object exists. |
| Present | `void (*present)(void *ctx, world_obj_id id, const char *type, const char *fields_json, world_node *into)` | The type def's form fn — called at `world_frame_end`, after settle, with the object's fields at the PRESENTED revision (buffered acts included: a turn in flight moves the projection). Fills the node via the world_node_* setters; must be pure (no commits, no turns). NULL = no kernel-driven form. |
| Absence | — | An object absent at the revision (erased, undone, aborted-away) leaves the frame entirely: the diff table, the serializer, and the paint-order array skip the node and its subtree — one frame, three walks, one rule. |
| Audit | `size_t world_frame_audit(const world *a)` | **ADR-0118.** The consistency audit: 0 = the picture is the world. Nonzero: ghosts (object nodes whose id left the presented world) or withdrawn provenance (the frame's entry left the visible prefix — undo moved past it). Re-frame before presenting. One-directional by design: the world moving on past the frame is the next frame's job, not a violation. |

## [K4] Vocabulary — the gate's affordance check

| Function | Signature | Notes |
|----------|-----------|-------|
| Define | `void world_vocab_define(world *a, const world_type_def *def)` | Binds a type to its verb table (`world_verb {verb, afforded}`); redefinition replaces. The table is borrowed, not copied — it must outlive the session. |
| Affordances | `size_t world_affordances(const world *a, world_obj_id id, const char **out, size_t max)` | The verbs afforded NOW — a function of the object's current fields, read from the same fold (no second store anywhere). |
| Turn's list | `size_t world_turn_affordances(const world_turn *t, world_obj_id id, const char **out, size_t max)` | The same list against the turn's PROVISIONAL world — what the turn may do next. |

---

## Ownership and threading

- An `world` owns every behavior, interactor, protocol, node tree, and entry created through it. `world_close` frees all of it; nothing else needs freeing.
- Single-threaded by contract (same as every predecessor kernel in this repo).
- Determinism: identical call scripts produce byte-identical `world_dump` output (the battery's master law); `wall_ms` is display metadata and never enters the dump.

## Verification surface

- `make test_world` — the 315-law battery, one law per claim.
- `make check-examples` — the stdout tours (canonical + pixel + world + the task board — a real application consuming the whole face) vs their committed goldens; the window tours run in CI on their platforms.
- The mutation baseline (`scripts/mutation_baseline.sh`) must kill every registered mutant — the census pairs the count (docs/reference/testing.md).
- `make check-coverage` — the coverage ratchet: the union of every stdout asset, floored by `tests/coverage_floors.txt` (ADR-0121).
