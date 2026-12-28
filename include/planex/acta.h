/*
 * acta.h — the Acta kernel (ADR-0097): state ≡ fold over an attested
 * history of acts.
 *
 * THE NAME. "Acta" is Latin for "things done" — the recorded acts. The
 * Acta Diurna (Rome, 59 BC, established under Julius Caesar) was the
 * first public daily record of acts in history: an ordered, shared,
 * publicly posted account both sides of the city could read and hold
 * each other to. That is exactly this kernel's thesis of what a UI is:
 *
 *   A UI is the coupling between two asymmetric systems — a slow
 *   intentional system (~10 bits/s; Zheng & Meister, Neuron
 *   113(2):192-204, 2025) and a fast computational system — and the
 *   only medium the coupling has is a history of acts both sides have
 *   confirmed. State ≡ fold over that history.
 *
 * The route is named, not lettered. It is not "Path D": it exits the
 * A/B/C taxonomy (component tree / immediate mode / constraint graph)
 * because those are answers to "how to build widgets"; Acta starts
 * one question lower, at "what is a UI", and derives the mechanisms.
 * See docs/concepts/canonical/2026-12-27-acta-route.md.
 *
 * THE EIGHT LAWS (each with its alternatives table in the route doc;
 * each law's API group is marked [L1]..[L8] below):
 *
 *   L1 TICK      one causal order. Every entry's identity IS its
 *                logical instant; there is no second time source.
 *                (Lustre/Esterel's lesson: order suffices; a second
 *                clock corrupts.) wall_ms is display-only.
 *   L2 ACTA      the ledger is the single truth. Append-only; state
 *                ≡ fold(prefix[1..cursor]); undo = cursor left, redo
 *                = cursor right; a new act after undo truncates the
 *                unconfirmed tail (one history, never two).
 *   L3 BEHAVIOR  time-varying state is a pure function of the tick,
 *                sampled per frame, writing no entry; it becomes
 *                history only by commit. (Elliott & Hudak, ICFP 1997
 *                — behaviors vs events.)
 *   L4 TRACE     every propagation is auditable: frame_end commits
 *                one present.frame entry whose payload carries the
 *                repair readout {nodes, added, removed, changed,
 *                depth, sampled} — the readout is ledger-first-class.
 *   L5 PRESENT   what the human perceives is one typed presentation
 *                tree; every channel (display, a11y, test snapshot)
 *                serializes the SAME canonical bytes — no drift by
 *                construction. (Genera's presentation types, 1986.)
 *   L6 ACT       input compiles to a typed command on a presentation
 *                object (acta_command); interaction behaviors are
 *                state machines mounted on objects, and a machine's
 *                state is a FOLD of its transition entries — undo
 *                rolls behavior machines back for free.
 *   L7 PROTOCOL  machine-side promises run an open→complete/cancel
 *                protocol; the completion's justification pointer
 *                names the promise it closes. (Winograd & Flores'
 *                conversation for action, 1986.)
 *   L8 CONSTANTS the coupling's physical parameters live in one
 *                cited config: MHP cycles (Card, Moran & Newell
 *                1983), Cowan's 4±1 chunks (BBS 24(1), 2001), the
 *                10 bits/s human bandwidth (Zheng & Meister 2025).
 *
 * Ownership: an acta owns everything created through it (behaviors,
 * interactors, protocols, frames, entries). acta_close frees all.
 * Single-threaded by contract (same as the band kernel before it).
 * Zero external dependencies. C17.
 *
 * Status: v0.18.0 — the architecture face (v9 architecture line,
 * ADR-0097/0098: Acta is the kernel; the legacy band-kernel line is
 * retired to the archive tag legacy-band-kernel-2026-12-28).
 * v0.12.0 (ADR-0099): the pixel channel — the raster and its BMP
 * writer join law 5's face (the first pixel path on main since the
 * retirement; the channel renders the committed frame's declared
 * visuals: rects, flags-driven colors, the 8x16 bitmap face).
 * v0.13.0 (ADR-0100): compaction — law 2's memory management. The
 * confirmed prefix folds into ONE epoch marker (seqs never
 * renumbered, the checkpoint rides the marker, the audit text is
 * handed to the caller); the fold is the undo floor.
 * v0.13.1 (ADR-0101): the fuzz campaign — the dual-driver harness
 * (tests/fuzz_acta.c): random API interleavings against the twin-
 * session determinism oracle and seven invariants, nightly.
 * v0.13.2 (ADR-0102): the window leg, leg 1 — X11 as the pixel
 * channel's first platform consumer (examples/acta_window.c; the
 * kernel stays dependency-free — no API change).
 * v0.14.0 (ADR-0103): the restore leg — law 2's persistence
 * half. acta_restore replays an archive (canonical dump lines,
 * stitched in order) into the session through the single gate;
 * the gate gains the ledger's text invariants (kinds are one
 * line without '|', payloads are one line, the epoch's kind is
 * reserved) so the dump stays a total round-trip format.
 */
#ifndef PLANEX_ACTA_H
#define PLANEX_ACTA_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/* The version triple (the glossary's "Applies to" pairs with this
 * define — check_doc_freshness's version pairing; the single place
 * the shipping version lives since ADR-0098 retired planex.h). */
#define PLANEX_VERSION_MAJOR 0
#define PLANEX_VERSION_MINOR 18
#define PLANEX_VERSION_PATCH 0
#define PLANEX_VERSION "0.18.0"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Law 1: one time source -------------------------------------
 * acta_seq IS the logical instant (the tick). Entries get dense
 * 1..n identities; "now" is the cursor's entry. There is no other
 * clock with causal meaning; wall_ms on the entry struct is display
 * metadata only and never appears in acta_dump (the determinism
 * contract). */
typedef long long acta_seq;
typedef long long acta_tick;           /* same value space, second
                                        * name for the instant role */

typedef enum { ACTA_HUMAN = 0, ACTA_MACHINE = 1 } acta_actor;

/* The typed header an entry may carry (law 6/7 machinery): folds
 * read these struct fields directly — no payload parsing anywhere.
 * All pointers are borrowed at commit time and copied internally. */
typedef struct {
    const char *machine;   /* which behavior machine / protocol */
    const char *on;        /* which presentation object (path) */
    const char *from;      /* transition source state */
    const char *to;        /* transition target state */
} acta_meta;

typedef struct {
    acta_seq     seq;      /* == its tick (law 1) */
    const char  *kind;     /* borrowed from the kernel's copy */
    const char  *payload;  /* canonical JSON text (kernel-owned) */
    const acta_seq *just;  /* justification pointers (kernel copy) */
    int          njust;
    acta_actor   actor;
    double       wall_ms;  /* DISPLAY-ONLY (never causal, never dumped) */
    acta_meta    meta;     /* typed header (fields may be NULL) */
} acta_entry;

typedef struct acta            acta;
typedef struct acta_behavior   acta_behavior;
typedef struct acta_node       acta_node;
typedef struct acta_interactor acta_interactor;
typedef struct acta_protocol   acta_protocol;

/* ---- Law 8: the human contract ---------------------------------- */
typedef struct {
    int cycle_ms;            /* 70  — cognitive cycle (MHP 1983) */
    int perceptual_ms;       /* 100 — perceptual cycle (MHP 1983) */
    int motor_ms;            /* 70  — motor cycle (MHP 1983) */
    int attention_ms;        /* 7000 — WM decay half-life (MHP 1983) */
    int wm_chunks;           /* 4   — Cowan's correction (2001) */
    int human_bits_per_sec;  /* 10  — Zheng & Meister (2025) */
} acta_constants;
extern const acta_constants ACTA_CONSTANTS;

typedef enum {
    ACTA_LOD_STALE = 0,      /* over 4x budget: drop the frame */
    ACTA_LOD_SKELETAL = 1,   /* within 4x: bare structure */
    ACTA_LOD_REDUCED = 2,    /* within 2x: degraded detail */
    ACTA_LOD_FULL = 3        /* within budget */
} acta_lod;
/* The frame-budget ladder: which rung a frame of cost_ms earns under
 * budget_ms. Frame budgets derive from ACTA_CONSTANTS, not magic. */
acta_lod acta_budget_decide(double budget_ms, double cost_ms);

/* ---- Law 4: the propagation readout ----------------------------- */

/* The damage region list's cap (ADR-0110): the trace carries at
 * most this many merged rectangles — the honest frugality bound
 * (a damage list that grew with the tree would be a second tree).
 * Over the cap, the closest pair merges; the union box is always
 * exact. */
#define ACTA_DAMAGE_MAX 8

typedef struct {
    acta_tick from;      /* tick of the previous frame (0 if first) */
    acta_tick to;        /* tick of this frame's entry */
    int nodes;           /* nodes in the new tree */
    int added;           /* paths present now, absent before */
    int removed;         /* paths present before, absent now */
    int changed;         /* paths present in both, content differing */
    int depth;           /* tree depth */
    int sampled;         /* behavior samples taken during this frame */
    /* L4's WHERE (ADR-0106): the bounding box of everything that
     * owes ink — every added/removed/changed node's rect (a changed
     * node owes BOTH its old and its new area), unioned. Nodes
     * without rects paint nothing and do not extend it; a rect with
     * non-positive extent paints nothing and owes nothing.
     * has_damage is false when nothing changed or nothing that
     * changed declared a paintable rect: no region owes a repaint.
     * The damage box rides the frame entry's payload ("damage":
     * [x,y,w,h] or null) — ledger-first-class like the rest of the
     * readout — and is the natural region for
     * acta_raster_render_region. */
    double damage_x, damage_y, damage_w, damage_h;
    bool   has_damage;
    /* L4's WHERE, at region granularity (ADR-0110): the owed ink
     * as a MERGED LIST of up to ACTA_DAMAGE_MAX rectangles — two
     * disjoint changes stay two regions (the channel re-renders
     * each box) instead of one over-wide bounding box. damage_x/
     * y/w/h remain the UNION of the regions (the blit's one-box
     * convenience, unchanged since ADR-0106). Regions merge when
     * they overlap or touch; over the cap, the closest pair merges
     * (smallest union-area increase). nregions == 0 exactly when
     * has_damage is false. */
    int nregions;
    double regions[ACTA_DAMAGE_MAX][4];   /* [i] = x, y, w, h */
} acta_trace;

/* ---- Law 2: the acta (ledger + cursor + fold) -------------------- */

/* Open a session. The name is display metadata (logs, dumps). */
acta *acta_open(const char *name);
void  acta_close(acta *a);

/* THE single mutation gate of the whole kernel. Every state change —
 * app acts, commands, behavior commits, frames, transitions, protocol
 * steps — goes through this one function (the law the band kernel
 * taught: one gate, everything auditable). Appends one entry; returns
 * its seq (== its tick), or 0 on rejection:
 *   - NULL acta/kind;
 *   - a justification pointer outside [1, head] (justifications are
 *     backward-only: an act may cite only what is already history).
 * If the cursor sits left of the head (an undone present), the new
 * act TRUNCATES the unconfirmed tail — one history, never two. */
acta_seq acta_commit(acta *a, const char *kind, const char *payload_json,
                     const acta_seq *just, int njust, acta_actor who,
                     const acta_meta *meta);

/* now == the cursor's seq (0 before the first act). head == the same:
 * the visible present's last entry (the invisible physical tail is
 * reachable only by redo). */
acta_tick acta_now(const acta *a);
acta_seq  acta_head(const acta *a);
size_t    acta_len(const acta *a);          /* visible entries */
const acta_entry *acta_at(const acta *a, acta_seq s);  /* NULL if
                              s outside [1, cursor] — the present
                              cannot see the unconfirmed tail */

typedef void (*acta_fold_fn)(void *acc, const acta_entry *e);
/* Fold the visible prefix [1..cursor] in causal order. This is the
 * state definition: state ≡ acta_fold(a). */
void acta_fold(const acta *a, acta_fold_fn fn, void *acc);

/* The justification chain of s, oldest first (transitive justs).
 * Returns the count written (capped at max). All chains stay inside
 * the visible prefix: justifications point backward only. */
size_t acta_why(const acta *a, acta_seq s, acta_seq *chain, size_t max);

acta_seq acta_undo(acta *a);         /* cursor left; 0 if at 0 */
acta_seq acta_redo(acta *a);         /* cursor right; 0 if at head */
bool acta_can_undo(const acta *a);
bool acta_can_redo(const acta *a);

/* Canonical dump of the visible ledger: one line per entry
 * ("seq|tick|actor|kind|just=[..]|payload"), wall_ms deliberately
 * absent (the determinism contract's ground truth). Kernel-owned
 * buffer, valid until the next acta_dump on the same acta. After
 * compaction the folded prefix is ONE "acta.compact" line (the
 * epoch marker claiming the range's last seq). */
const char *acta_dump(acta *a);

/* ---- Law 2, memory management: compaction (ADR-0100) ------------- */

/* Fold the confirmed prefix [1..head-keep] into the epoch — ONE
 * "acta.compact" marker record — keeping the newest `keep` entries
 * live. Long sessions stop growing without bound; the ledger keeps
 * its semantics: seqs are NEVER renumbered (an entry's identity is
 * its instant — compaction must not forge identities), state ≡
 * fold still holds (the epoch participates as one entry), and
 * justifications that cite the folded past resolve to the epoch
 * (why-chains end there, honestly).
 *
 * `checkpoint_json` is the CALLER's state checkpoint — arbitrary
 * JSON (or NULL) embedded verbatim in the epoch marker's payload.
 * The band kernel's snapshot lesson (ADR-0051's §4b): without a
 * checkpoint, folding would silently change what an app's state
 * fold computes; with it, the app's fold pattern is "on the epoch,
 * restore from its checkpoint; on other entries, fold as before".
 *
 * Preconditions (violations return -1, nothing folded):
 *   - the present is confirmed: cursor == head (an undone tail is
 *     the caller's live decision, not the kernel's to fold);
 *   - no registered machine's last transition lies inside the fold
 *     window (folding it would silently reset the machine's state);
 *   - no protocol handle would fold SPLIT or while open (ADR-0104:
 *     a promise's lifecycle is atomic — the open entry may fold
 *     only when the promise is closed AND its closure folds with
 *     it; a still-open promise's open entry stays live).
 * Returns the new floor (the folded count, >= 1), 0 when the window
 * is not full (head <= keep: nothing to fold, idempotent), or -1.
 *
 * The audit handoff: the kernel never silently destroys audit data.
 * When archive_out is non-NULL it receives (malloc'd; caller frees
 * with free()) the newly folded segment's canonical dump — the same
 * line format acta_dump prints, true seqs, stitchable in order
 * across repeated compactions. NULL archive_out = the caller
 * explicitly declines the archive; the epoch's payload still
 * records the segment's FNV-1a (verifiable against the text, the
 * same hash family the kernel's signatures use).
 *
 * The registered cost: the fold is the undo floor — acta_undo
 * stops at the epoch (the folded past is one atomic record); the
 * caller that needs it back reads its archive. */
acta_seq acta_compact(acta *a, size_t keep,
                      const char *checkpoint_json,
                      char **archive_out);

/* The compaction floor: the number of folded acts (0 = never
 * compacted). acta_undo cannot go below it. */
acta_seq acta_floor(const acta *a);

/* ---- Law 2, memory: the certified checkpoint (ADR-0107) --------- */

/* The kernel-visible state digest: canonical JSON
 *   {"cursor":N,"machines":{"name":"state",...},
 *    "protocols":[["name",open_seq,"open"|"closed"],...]}
 * — every REGISTERED interactor's current state, every REGISTERED
 * protocol's open/closed answer with its promise's identity, and
 * the cursor. Alphabetical by name (a function of the STATE, not of
 * registration order); no fold field (restore rebuilds the pure
 * form — the digest must not see the fold). Caller owns the text,
 * frees with free(); NULL only for a==NULL or allocation failure.
 *
 * What the digest IS: the kernel's own folds, exactly — the state
 * acta_dispatch would read, the openness acta_protocol_is_open
 * answers, nothing cached, nothing app-shaped. What the digest is
 * NOT: a substitute for the app's own checkpoint (the app's state
 * domain is the app's; acta_compact's checkpoint_json still rides
 * the marker verbatim). */
char *acta_checkpoint(const acta *a);

/* The epoch marker's recorded checkpoint text (kernel-owned
 * buffer, valid until the next call on the same acta). NULL when
 * the session was never compacted or the fold recorded no
 * checkpoint (the caller declined; the marker's "null"). A
 * CALLER-supplied checkpoint comes back verbatim — the kernel
 * records it, it does not vouch for it. */
const char *acta_checkpoint_recorded(const acta *a);

/* True iff the recorded checkpoint is a kernel digest that still
 * describes the visible state (the recomputed digest equals the
 * recorded text). True right after acta_compact_k (the compaction
 * law, CHECKED: the fold changed nothing the digest reads — the
 * guards keep every input invariant); true after a faithful
 * restore of the fold-time archive with the machinery re-attached;
 * false once the session commits past the folded state, and false
 * for caller-supplied or declined checkpoints. */
bool acta_checkpoint_certified(const acta *a);

/* Compaction whose checkpoint is the kernel digest — the certified
 * leg: the same fold, the same archive, with a checkpoint the
 * kernel can vouch for end-to-end (digest at fold time == digest
 * recomputed after == digest of the restored archive). Same
 * contract and preconditions as acta_compact. */
acta_seq acta_compact_k(acta *a, size_t keep, char **archive_out);

/* ---- Law 2, persistence: restore (ADR-0103) -------------------- */

/* Replay an ARCHIVE — canonical dump lines, the same format
 * acta_dump prints and acta_compact hands out (stitch the segments
 * in order; the format is "seq|tick|actor|kind|just=[..]|payload",
 * one line per entry, payload to end of line) — into the session
 * THROUGH THE SINGLE GATE: every restored entry is a real entry,
 * assigned the seq the archive claims, auditable, undoable,
 * re-dumpable. There is no bulk back door and no identity
 * forging: the parser refuses a first seq that is not head+1 (a
 * gap, a restart, a foreign history), a tick that disagrees with
 * its seq (L1: a forged instant is a second clock), an epoch line
 * (kind "acta.compact" — a compacted DUMP is not a stitched
 * ARCHIVE; hand the segments plus the dump's live tail instead:
 * the recipe is Decision 6 of the ADR), a malformed line (bad
 * actor token, broken just list, missing fields), and a
 * justification that cites the future.
 *
 * The typed header is REBUILT from the payload — the writers'
 * inverse table: dispatch's {"machine","on","from","to"} restores
 * all four fields, a command's {"on"} restores its object, the
 * protocol writers' {"name"} restores the promise's name where
 * meta.machine carried it — so machine-state folds land where the
 * original's did (mounts and handles are caller-owned objects:
 * re-create them; the FOLD is the state, the fold is restored).
 *
 * Preconditions (violations return -1, NOTHING applied — restore
 * is atomic, whole-archive-or-nothing):
 *   - the present is confirmed (cursor == head: an undone tail is
 *     a live decision a bulk replay must not truncate silently);
 *   - the archive's first seq == head+1 and its seqs are dense.
 * Returns the number of entries restored (0 for empty text), or
 * -1 on refusal. After a restore the session's dump is
 * byte-identical to the archive text (the persistence law,
 * battery-pinned): dump . restore = identity.
 *
 * What restore does NOT rebuild (the projection rule): the last
 * frame's projection (acta_serialize/acta_hit/the raster still
 * answer the session's last BUILT frame until the next
 * acta_frame_end), behavior objects, mounts, and protocol
 * handles — history is the medium; projections and live objects
 * are re-derived by the caller. Protocol handles re-attach by
 * adoption (acta_protocol_adopt, ADR-0105): the open/closed FOLD
 * restore rebuilds IS the promise; adopt wraps it in a handle. */
long acta_restore(acta *a, const char *archive_text);

/* ---- Law 3: behaviors (sampled state) ---------------------------- */

/* A pure function of the tick. fn(ctx, t) must be deterministic:
 * same tick, same value — that is the purity the law battery pins. */
typedef double (*acta_sample_fn)(void *ctx, acta_tick t);

acta_behavior *acta_behavior_new(acta *a, const char *name,
                                 acta_sample_fn fn, void *ctx);
/* Evaluate at "now". Writes NO entry (the sampling law: sampled
 * state is not history). Counts toward this frame's trace.sampled. */
double acta_behavior_sample(const acta_behavior *b);
/* Commit a value to history: exactly one "behavior.commit" entry
 * {"name":...,"value":...}. Returns its seq. */
acta_seq acta_behavior_commit(acta_behavior *b, double value);

/* ---- Law 4: the trace readout of the last frame ------------------ */
const acta_trace *acta_trace_last(const acta *a);   /* NULL if none */

/* ---- Law 5: the presentation tree -------------------------------- */

/* Begin a frame build. Discards the previous frame's nodes (the tree
 * is a projection, rebuildable by law; identity is the PATH, which
 * survives rebuilds). Returns the root node ("app" role). */
acta_node *acta_frame_begin(acta *a);
acta_node *acta_node_child(acta_node *parent, const char *role,
                           const char *name);
/* Declarative content setters (each call replaces that field). */
void acta_node_text(acta_node *n, const char *text);
void acta_node_value(acta_node *n, double value);
void acta_node_rect(acta_node *n, double x, double y, double w, double h);
void acta_node_flag(acta_node *n, const char *key, const char *value);

/* End the frame: compute the repair readout vs the previous frame
 * (law 4), serialize the tree to canonical bytes, and commit exactly
 * ONE "present.frame" entry whose payload embeds both — the frame is
 * an act of the machine, part of the shared history (what was shown
 * is replayable). The entry's just = (the head at frame_begin):
 * "this frame is justified by the prefix it projected". Returns the
 * entry's seq. */
acta_seq acta_frame_end(acta *a);

/* The canonical serialization of the last committed frame —
 * byte-identical to that frame entry's payload tree section (the
 * no-drift law: one render function behind every channel). */
const char *acta_serialize(const acta *a);

/* Typed hit: deepest node whose rect contains (x,y); later siblings
 * win ties (paint order). NULL on miss. Borrowed until the next
 * frame_begin. */
const acta_node *acta_hit(const acta *a, double x, double y);
/* The node's identity path, borrowed ("/app/row/btn-inc" style). */
const char *acta_node_path(const acta_node *n);

/* ---- Law 5, the pixel channel: the software raster (ADR-0099) --- */

/* The display channel of law 5: a deterministic software raster
 * that projects the SAME committed frame acta_serialize renders —
 * one walk over one tree, no second render path, no state of its
 * own (pixels are a projection, never a truth source). Caller
 * owns the raster; nothing in the acta knows it exists. */
typedef struct acta_raster acta_raster;

acta_raster *acta_raster_new(int width, int height);
void         acta_raster_free(acta_raster *r);
int          acta_raster_width(const acta_raster *r);
int          acta_raster_height(const acta_raster *r);

/* Project the last committed frame into the raster (the declared-
 * visuals law — the channel invents nothing):
 *   - the canvas clears to the root's "bg" flag (default #FFFFFF);
 *   - a node with a rect fills it: flag "bg" (default #FFFFFF);
 *     colors parse as "#RRGGBB", six hex digits, case-insensitive;
 *     an unparseable color counts as absent (defaults apply);
 *   - a node with BOTH rect and text draws the text inside the
 *     rect: flag "fg" (default #000000), the 8x16 bitmap face,
 *     anchored 2px inside the rect, '\n' advancing one 16px line,
 *     clipped to the node's own rect and the raster; a rect covers
 *     the integer pixels whose top-left corner lies inside it —
 *     the same containment acta_hit uses, so what you can hit is
 *     what you can see;
 *   - tree order is paint order: later nodes paint over earlier
 *     ones (the same rule the hit tie-break encodes).
 * No frame committed yet -> the white canvas alone. Deterministic:
 * the same frame always renders the same pixels (no wall time, no
 * addresses anywhere in the path — the battery pins this). */
void acta_raster_render(const acta *a, acta_raster *r);

/* Render only the sub-rectangle [x, y, x+w, y+h) of the raster
 * (ADR-0106): the SAME one walk acta_raster_render makes, with
 * every write — the canvas clear included — clipped to the region.
 * The region law: inside the region the pixels are identical to a
 * full render (battery-pinned); outside it they are untouched. The
 * damage box (acta_trace_last's damage fields) is the natural
 * region: what changed is all that owes ink — the window consumer
 * re-renders and re-blits exactly that. Bounds are clipped to the
 * raster; an empty or negative-extent region repaints nothing. */
void acta_raster_render_region(const acta *a, acta_raster *r,
                               int x, int y, int w, int h);

/* The ladder, wired to the channel (ADR-0110): render the region
 * [x,y,w,h] (the whole canvas if w/h < 0) at the earned rung —
 *   ACTA_LOD_FULL      fills + text (acta_raster_render's pixels)
 *   ACTA_LOD_REDUCED   fills + one placeholder bar per text line
 *                      (the bar covers the line's cell extent —
 *                      wireframe honesty: cheaper than glyphs,
 *                      same footprint)
 *   ACTA_LOD_SKELETAL  fills only (bare structure — no text ink)
 *   ACTA_LOD_STALE     nothing (the frame is dropped; the caller
 *                      keeps the last raster — the budget ladder's
 *                      own contract)
 * Subtrees whose bounds miss the region are culled wholesale (the
 * walk is region-shaped, not just the writes). The rung is the
 * CALLER's decision: the app measures cost and budget against
 * ACTA_CONSTANTS and calls acta_budget_decide; the kernel stays
 * clock-free (L1 — wall_ms is display-only, and the ladder's
 * inputs are the app's measurements, not the kernel's). */
void acta_raster_render_lod(const acta *a, acta_raster *r,
                            int x, int y, int w, int h, acta_lod lod);

/* The frugality probe (ADR-0110): how many nodes the last render
 * walk VISITED (painted or recursed into — a culled subtree's
 * nodes are not visited). The culling law's observable: the full
 * render visits nframe nodes; a region render that misses a
 * subtree visits fewer. Observability for tests and profilers;
 * apps do not need this. */
int acta_raster_walked(const acta_raster *r);

/* Pixel read (tests, goldens, channels): 0x00RRGGBB. Outside the
 * raster or before any render: the white default (the raster is
 * opaque like a screen; there is no alpha path). */
uint32_t acta_raster_pixel(const acta_raster *r, int x, int y);

/* Write a deterministic 24-bit BMP (BITMAPINFOHEADER, bottom-up
 * rows padded to 4 bytes, no timestamps): the same raster always
 * writes the same bytes. Returns 0 on success, -1 on argument or
 * I/O errors. The 54-byte header is a pure function of the pixel
 * array — nothing else enters the file. */
int acta_raster_write_bmp(const acta_raster *r, const char *path);

/* ---- Law 6: the act path ----------------------------------------- */

/* A transition: on `event`, from state `from`, append an entry of
 * kind `entry_kind` and move to state `to`. Tables are static const
 * arrays; the interactor copies the strings it needs. */
typedef struct {
    const char *event;
    const char *from;
    const char *entry_kind;
    const char *to;
} acta_transition;

acta_interactor *acta_interactor_new(acta *a, const char *name,
                                     const char *initial_state,
                                     const acta_transition *table,
                                     int n);
/* Mount / unmount a machine on a presentation object (by path).
 * Many-to-many; both idempotent. A mount is the declared affordance:
 * "this object offers this machine's behaviors". */
void acta_mount(acta *a, acta_interactor *m, const char *node_path);
void acta_unmount(acta *a, acta_interactor *m, const char *node_path);

/* Dispatch an event. The machine's current state is a FOLD of its
 * transition entries in the visible prefix (undo-correct by
 * construction). Transition-only:
 *   - no mount for (m, node_path)        → 0, no entry, no work;
 *   - no transition from state on event  → 0, no entry, no work;
 *   - transition found → exactly one entry {machine,on,from,to}.
 * Returns the entry's seq. */
acta_seq acta_dispatch(acta *a, acta_interactor *m, const char *event,
                       const char *node_path);

/* Compile a hit into a typed command: one "act.command" entry
 * {"on":path,"command":...,"x":...,"y":...}. A click is a command to
 * a typed object, never a bare coordinate (Genera's law). */
acta_seq acta_command(acta *a, const char *node_path,
                      const char *command, double x, double y);

/* ---- Law 7: the commitment protocol ------------------------------ */

/* Open a machine-side promise: one "protocol.open" entry
 * {"name":...,"kind":expects}. The handle stays queryable for the
 * session's life (history is never rewritten; the cursor decides
 * what is visible). */
acta_protocol *acta_protocol_open(acta *a, const char *name,
                                  const char *expects);
/* Complete the promise: one "protocol.complete" entry whose just =
 * (the open entry's seq) — the closure pointer. Returns 0 (no entry)
 * if the promise is not visibly open. */
acta_seq acta_protocol_complete(acta_protocol *p, const char *payload_json);
/* Cancel the promise: one "protocol.cancel" entry, same closure
 * pointer discipline. */
acta_seq acta_protocol_cancel(acta_protocol *p, const char *reason);
/* Is the promise open in the VISIBLE present? (A fold: undo before
 * the completion re-opens it.) A promise whose lifecycle is inside
 * the epoch answers closed — the guard folds lifecycles whole, so
 * the fold is itself the proof (ADR-0104). */
bool acta_protocol_is_open(const acta_protocol *p);

/* Adopt a promise that is already history (ADR-0105): wrap the
 * protocol.open entry at `open_seq` in a live handle — the
 * restored session's continuation path (restore rebuilds the FOLD;
 * adopt re-attaches the CONVERSATION). The entry must be a VISIBLE
 * protocol.open act whose payload carries a "name" (the kernel's
 * writers always write it): a folded promise refuses for free (the
 * epoch answers as itself, kind acta.compact — a folded lifecycle
 * is atomic, there is no conversation left to attach), and so do
 * invisible seqs and non-protocol.open kinds. The handle answers
 * through the same folds acta_protocol_open's handles do (is_open,
 * complete, cancel, the compaction guard); adopting the same entry
 * twice yields two handles with the same answers — the fold is the
 * state, the handle is a lens. */
acta_protocol *acta_protocol_adopt(acta *a, acta_seq open_seq);

#ifdef __cplusplus
}
#endif
#endif /* PLANEX_ACTA_H */
