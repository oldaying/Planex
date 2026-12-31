/*
 * world_internal.h — the world kernel's internal faces (ADR-0097).
 *
 * The world kernel is self-contained BY DESIGN: it calls no px_* and
 * no v6_tape_* face, includes no plane header, owns its own ledger.
 * (The legacy surface keeps its three-plane registry; world is
 * registered there as a state owner for the one-way check and calls
 * nothing upward — structurally true, trivially checked.)
 *
 * Plane tags inside the kernel itself (the same one-way discipline,
 * one level down):
 *   WORLD-CORE      the ledger, tick, cursor, fold, dump   (owns state)
 *   WORLD-DERIVED   behaviors, presentations, interactors, protocols
 *                  (pure machinery over the core; their only mutation
 *                  is world_commit — the same single gate)
 */
#ifndef PLANEX_WORLD_INTERNAL_H
#define PLANEX_WORLD_INTERNAL_H

#include "planex/world.h"

#include <stdlib.h>
#include <string.h>

/* ---- growable byte buffer (the kernel's only allocation shape) ---- */
typedef struct {
    char  *p;
    size_t n, cap;
    int    oom;       /* a growth was refused: every put is a no-op until
                       * the owner turns the flag into its own refusal
                       * (ADR-0122 — a buffer never aborts the process) */
} world_buf;

void  world_buf_reserve(world_buf *b, size_t extra);
void  world_buf_puts(world_buf *b, const char *s);
void  world_buf_putc(world_buf *b, char c);
void  world_buf_printf(world_buf *b, const char *fmt, ...);
void  world_buf_free(world_buf *b);
void  world__json_escape(world_buf *b, const char *s);

/* the ONE escaping rule behind every channel's bytes (present.c;
 * semantics.c serializes with it too — ADR-0123) */

/* the ONE UTF-8 decoder behind every text surface (textpos.c, the
 * raster's old private copy moved house — ADR-0126). Decodes the
 * sequence at *pp; advances by its width; an invalid or truncated
 * lead advances ONE byte and returns (uint32_t)-1 (the honest
 * degrade: never a stall). *width is the sequence's byte count.
 * The contract assumes the buffer is NUL-terminated past the
 * sequence (the raster's text fields are); textpos.c's bounded
 * half decodes through a 4-byte window copy, never past len. */
uint32_t world__utf8_next(const unsigned char **pp, size_t *width);

/* string helpers (world_strdup(NULL) is NULL, like the surface's) */
char *world_strdup(const char *s);

/* display-only wall clock (C17 timespec_get; never causal, never
 * dumped — the determinism contract's excluded field) */
double world_wall_ms(void);

/* ---- the entry, internal form (owns all its strings) ---- */
typedef struct {
    world_entry pub;         /* kind/payload/just/meta point at copies */
} world_rec;

/* free one record's owned strings (NULL-safe; the record's slot
 * is NOT zeroed — callers that reuse the slot must memset). Shared
 * by core.c's teardown/truncation and restore.c's rollback. */
void world_free_rec(world_rec *r);

/* ---- the presentation node, internal form (ADR-0099 moved the
 * layout here from present.c: the pixel channel walks the SAME
 * committed frame array the serializer walks, which means reading
 * node fields — rect, text, flags — not calling setters. The node
 * stays opaque in the public face (world.h); only kernel files see
 * the layout, and only present.c may mutate a tree.) ---- */
struct world_node {
    char       *role;
    char       *name;
    char       *path;          /* identity: "/name/child/..." */
    char       *text;          /* nullable */
    double      value;
    bool        has_value;
    double      rx, ry, rw, rh;
    bool        has_rect;
    char      **flag_keys;     /* parallel kv arrays, owned copies */
    char      **flag_vals;
    int         nflags, capflags;
    world_node **children;
    int         nchildren, capchildren;
    world_node  *parent;
    world_obj_id obj_id;      /* K5 (ADR-0117): object binding —
                               * 0 = a plain node; >0 the node
                               * presents THIS object */
    bool         obj_ok;      /* K5: resolved at frame_end (after
                               * settle): the object is present at
                               * the revision; absent object nodes
                               * leave the frame (every walk skips) */
    /* the subtree's spatial summary (ADR-0110), computed once at
     * frame_push time (post-order: children fold into the parent):
     * the union of every rect in this subtree, and the subtree's
     * node count. The raster's region walk culls a subtree whose
     * bounds miss the clip — the ink a subtree can produce is
     * exactly within its bounds (every node paints only inside
     * its own rect), so the cull is structural, not heuristic. */
    double      sb_x0, sb_y0, sb_x1, sb_y1;
    bool        has_sb;
    int         nsub;          /* this subtree's node count (>= 1) */
};

/* the committed frame's flat node array (a->frame_nodes[0..nframe)),
 * in preorder == paint order — the one walk every channel shares
 * (the serializer in present.c, the raster in raster.c); NULL or
 * nframe==0 before the first world_frame_end. */

/* ---- the world session's internal faces (ADR-0114) ---------------- */

/* one resolved world object (owned copies; free with wobj_free) */
typedef struct {
    world_obj_id id;
    char       *type;    /* owned; NULL when absent */
    char       *fields; /* owned; NULL when absent */
    world_seq     stamp;  /* the seq of the last world entry that
                         * touched it (provisional: base + act index) */
} world__wobj;

void world__wobj_free(world__wobj *w);
void world__wobj_clear(world__wobj *w);

/* Resolve one object as of the visible prefix [1..upto] (the
 * epoch snapshot + the live window; upto >= a->base). Returns 1
 * present, 0 absent, -1 the prefix is folded away (upto < base).
 * Fields borrowed? NO — out receives owned copies. */
int world__at(const world *a, world_obj_id id, world_seq upto,
                   world__wobj *out);

/* The provisional resolution: the visible present + the open
 * turn's buffered acts (the PRESENTED world — what settle and
 * frame build against). Same returns. */
int world__prov(const world *a, world_obj_id id, world__wobj *out);

/* The world's membership stamp: the seq of the last visible
 * create/erase (provisional: + the turn's buffered create/erase
 * count). Enumerating is a dependency on this. */
world_seq world__member_stamp(const world *a, int provisional);

/* The vocabulary lookup (K4): the type def, or NULL. */
const world_type_def *world__type_find(const world *a, const char *type);

/* The change stream's material (ADR-0123; present.c owns the fsig
 * tables, semantics.c owns the scratch). Diffs the frame table at
 * `to` against the base table at `from` (from == 0: no base —
 * every row of `to` counts ADDED, exactly as the readout counted),
 * copying each change's path + kind into the world's sem scratch.
 * Returns the total change count; 0 when either table is gone (a
 * folded/GC'd base is the registered residual) or a copy failed
 * (the scratch emptied — the stream reads empty, the world
 * untouched). */
size_t world__fsig_diff(const world *a, world_seq to, world_seq from);

/* the semantics channel's teardown (semantics.c) */
void world__close_semantics(world *a);

/* Restore resync: raise the mint past every world.create id in
 * the VISIBLE prefix (restored identity must not collide). */
void world__resync_mint(world *a);

/* K3: the settle faces live in settle.c (frame_end calls the
 * first; world_close calls the second). */
size_t world__settle_frame(world *a);
void   world__close_settle(world *a);

/* The world at upto as a full map (compaction's snapshot: the
 * epoch carries the world IN MEMORY; the archive keeps the text).
 * Takes ownership of *out on success. */
int world__snapshot(const world *a, world_seq upto,
                         world__wobj **out, size_t *nout);



/* the turn's buffered act and the turn itself (ADR-0114, K2) —
 * shared by world.c (owner) and settle.c (the reader enumerates
 * the turn's buffered creates) */
typedef enum { TACT_CREATE = 0, TACT_ACT, TACT_ERASE } tact_kind;

typedef struct {
    tact_kind   kind;
    world_obj_id id;      /* the target; creates: the minted id */
    char       *verb;    /* owned; acts only */
    char       *type;    /* owned; creates only */
    char       *fields; /* owned */
    bool        staged;  /* K2 (ADR-0124): a STAGED write — a
                          * provisional replacement for ONE object
                          * (the composition's preedit): re-staging
                          * the same object replaces this entry in
                          * place, and the mixed forms refuse. At
                          * commit it lands as exactly one world.act
                          * — one undo step, as the buffered acts
                          * always did */
} tact;

struct world_turn {
    world         *a;
    world_actor    who;
    world_seq     base;          /* the visible present's seq at open */
    world_obj_id  *reads;        /* the read-set (deduped, in order) */
    size_t        nreads, capreads;
    tact         *acts;         /* the buffered acts, in order */
    size_t        nacts, capacts;
    world_obj_id  *created;      /* ids minted by buffered creates */
    size_t        ncreated, capcreated;
    int           status;       /* world_turn_status_val */
    world_obj_id  *conflicts;    /* filled at validation */
    size_t        nconflicts, capconflicts;
    world__wobj    scratch;      /* the borrow discipline's storage */
};

struct world {
    char        *name;
    world_rec    *entries;   /* physical array; seq s lives at [s-1-base] */
    size_t       n, cap;    /* n = head SEQ (dense from 1); cap = physical */
    size_t       cursor;    /* visible head seq: entries [1..cursor]      */
    size_t       base;      /* folded acts (ADR-0100): seqs [1..base] are
                             * the epoch; live records are [base+1..n].
                             * 0 = never compacted (the pure append form) */
    world_rec     epoch;     /* the fold's single marker record (valid when
                             * base > 0): kind "world.epoch", seq = base,
                             * no just (why-chains end at it honestly) */
    size_t       nsegments; /* compaction count (ADR-0100): how many
                             * segments the epoch merges; the payload
                             * reports it */
    world_buf     dump;      /* world_dump's buffer                     */
    char        *cp_scratch; /* world_checkpoint_recorded's borrowed
                              * text (stable until the next call — the
                              * same discipline as the dump buffer) */

    /* law 3: behaviors registered on this session */
    world_behavior **behaviors;
    size_t          nbeh, capbeh;
    int             samples_this_frame;   /* law 4's trace.sampled */

    /* law 5: the last committed frame */
    world_node **frame_nodes;   /* flat array of the LAST frame's nodes */
    size_t      nframe, capframe;
    world_buf    serialized;    /* the canonical bytes (the frame entry
                                * payload's tree section points here) */
    world_trace  trace;         /* the last frame's readout */
    world_node  *building;      /* non-NULL between begin/end */

    /* law 4: the per-frame signature tables (ADR-0108) — the
     * cursor-scoped diff's bases. One table per present.frame entry
     * the kernel itself built (sorted rows, owned path copies);
     * the base lookup serves the last table inside the VISIBLE
     * prefix (base < seq <= cursor). Opaque here; present.c owns
     * the layout, the storage, and the teardown. */
    struct world_fsig *fsigs;
    size_t            nfsig, capfsig;

    /* law 5's semantics channel (ADR-0123): the change stream's
     * scratch — path copies + their kinds, owned here (semantics.c
     * frees them at close), borrowed by the caller until the next
     * world_sem_changes call on this world. */
    char **sem_paths;
    world_sem_change_kind *sem_kinds;
    size_t nsem_paths, capsem_paths;

    /* law 6: mounts (machine, path) — the declared affordances */
    struct world_mount {
        world_interactor *m;
        char            *path;
    } *mounts;
    size_t nmount, capmount;

    world_interactor **interactors;   /* registry for close() */
    size_t            ninter, capinter;

    world_protocol **protocols;       /* registry for close() */
    size_t          nproto, capproto;
    /* the world session (ADR-0114): K1-K4 above the ledger */
    struct world_turn *open_turn;    /* K2: the ONE turn in flight */
    struct world_turn *turn_free;    /* K2: the turn object, reused
                                      * (session-scoped: one live
                                      * instance, reset at open) */
    world__wobj   wscratch;          /* K1: world_type/fields borrow
                                      * storage (the dump's own
                                      * buffer discipline) */
    world__wobj   *world_epoch;      /* K1: the fold's world snapshot
                                      * (compaction hands the world to
                                      * the epoch; the archive still
                                      * holds the entries as text) */
    size_t        n_world_epoch;
    world_obj_id   next_obj_id;       /* K1: the mint; never rewound */
    world_type_def *types;            /* K4: the vocabulary (type names
                                      * copied; verb tables borrowed) */
    size_t        ntypes, captypes;
    world_derive **derives;           /* K3: registered derived values */
    size_t        nder, capder;
    size_t        settle_gen;         /* K3: settle generation (the
                                       * at-most-once clock) */
};

/* ---- core.c faces (used by the derived files) ---- */

/* The single gate, internal convenience: commits with meta built from
 * explicit fields (NULLs allowed); payload_json may be NULL. */
world_seq world__commit(world *a, const char *kind, const char *payload_json,
                      const world_seq *just, int njust, world_actor who,
                      const char *machine, const char *on,
                      const char *from, const char *to);

/* The machine's visible state: fold the prefix for the last entry
 * whose meta.machine == name; return its meta.to (or initial_state
 * when none). Borrowed pointer into the entry array. */
const char *world__machine_state(const world *a, const char *name,
                                const char *initial_state);

/* The seq of the last visible entry whose meta.machine == name
 * (0 when none) — compaction's orphan guard reads it (ADR-0100). */
world_seq world__machine_last(const world *a, const char *name);

/* Compaction's live-machinery guards (ADR-0100): may the prefix up
 * to `floor` be folded without orphaning a registered machine (its
 * last transition) or a protocol handle (its open entry)? Each
 * lives in the file that owns the struct it reads. */
bool world__machines_foldable(const world *a, world_seq floor);
bool world__protocols_foldable(const world *a, world_seq floor);
bool world__turns_foldable(const world *a, world_seq floor);  /* ADR-0119:
                                      * an open turn's base refuses
                                      * the fold (world.c owns it) */

/* Is there, in [open_seq..cursor], a protocol.complete/cancel entry
 * whose just[0] == open_seq? (the closure pointer walk) */
bool world__protocol_closed(const world *a, world_seq open_seq);

/* The handle's promise identity (its open entry's seq) — the
 * checkpoint digest reads it (ADR-0107). */
world_seq world__protocol_open_seq(const world_protocol *p);

/* The interactor registry walk (ADR-0107's digest reads the
 * machinery the compaction guard protects): borrowed name/state
 * pairs in registration order; the struct stays private to
 * present.c. state folds through world__machine_state — the
 * digest claims what dispatch would see, nothing cached. */
size_t world__interactor_count(const world *a);
const char *world__interactor_name(const world *a, size_t i);
const char *world__interactor_state(const world *a, size_t i);

/* The protocol registry walk (the same digest discipline): name in
 * registration order; identity and openness via
 * world__protocol_open_seq / world_protocol_is_open. */
size_t world__protocol_count(const world *a);
const char *world__protocol_name(const world *a, size_t i);

/* The payload's string value for key (first occurrence, the span
 * between the quotes, borrowed; NULL when absent) — the writers'
 * inverse scanner, shared by restore's meta reconstruction and
 * protocol.c's adopt (ADR-0105). len_out may be NULL. */
const char *world__payload_value(const char *payload, const char *key,
                                size_t *len_out);

/* close faces (called by world_close in registration order) */
void world__close_present(world *a);   /* trees, serialized, mounts,
                                      * interactors */
void world__close_behavior(world *a);  /* the behavior registry */
void world__close_protocol(world *a);  /* the protocol registry */
void world__close_settle(world *a);  /* the derives (ADR-0114, K3) */
void world__close_session(world *a);   /* the turn, the epoch snapshot,
                                      * the vocabulary (ADR-0114, K1/K2/K4) */

#endif /* PLANEX_WORLD_INTERNAL_H */
