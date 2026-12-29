/*
 * acta_internal.h — the Acta kernel's internal faces (ADR-0097).
 *
 * The Acta kernel is self-contained BY DESIGN: it calls no px_* and
 * no v6_tape_* face, includes no plane header, owns its own ledger.
 * (The legacy surface keeps its three-plane registry; Acta is
 * registered there as a state owner for the one-way check and calls
 * nothing upward — structurally true, trivially checked.)
 *
 * Plane tags inside the kernel itself (the same one-way discipline,
 * one level down):
 *   ACTA-CORE      the ledger, tick, cursor, fold, dump   (owns state)
 *   ACTA-DERIVED   behaviors, presentations, interactors, protocols
 *                  (pure machinery over the core; their only mutation
 *                  is acta_commit — the same single gate)
 */
#ifndef PLANEX_ACTA_INTERNAL_H
#define PLANEX_ACTA_INTERNAL_H

#include "planex/acta.h"

#include <stdlib.h>
#include <string.h>

/* ---- growable byte buffer (the kernel's only allocation shape) ---- */
typedef struct {
    char  *p;
    size_t n, cap;
} acta_buf;

void  acta_buf_reserve(acta_buf *b, size_t extra);
void  acta_buf_puts(acta_buf *b, const char *s);
void  acta_buf_putc(acta_buf *b, char c);
void  acta_buf_printf(acta_buf *b, const char *fmt, ...);
void  acta_buf_free(acta_buf *b);

/* string helpers (acta_strdup(NULL) is NULL, like the surface's) */
char *acta_strdup(const char *s);

/* display-only wall clock (C17 timespec_get; never causal, never
 * dumped — the determinism contract's excluded field) */
double acta_wall_ms(void);

/* ---- the entry, internal form (owns all its strings) ---- */
typedef struct {
    acta_entry pub;         /* kind/payload/just/meta point at copies */
} acta_rec;

/* free one record's owned strings (NULL-safe; the record's slot
 * is NOT zeroed — callers that reuse the slot must memset). Shared
 * by core.c's teardown/truncation and restore.c's rollback. */
void acta_free_rec(acta_rec *r);

/* ---- the presentation node, internal form (ADR-0099 moved the
 * layout here from present.c: the pixel channel walks the SAME
 * committed frame array the serializer walks, which means reading
 * node fields — rect, text, flags — not calling setters. The node
 * stays opaque in the public face (acta.h); only kernel files see
 * the layout, and only present.c may mutate a tree.) ---- */
struct acta_node {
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
    acta_node **children;
    int         nchildren, capchildren;
    acta_node  *parent;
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
 * nframe==0 before the first acta_frame_end. */

/* ---- the world session's internal faces (ADR-0114) ---------------- */

/* one resolved world object (owned copies; free with wobj_free) */
typedef struct {
    acta_obj_id id;
    char       *type;    /* owned; NULL when absent */
    char       *fields; /* owned; NULL when absent */
    acta_seq     stamp;  /* the seq of the last world entry that
                         * touched it (provisional: base + act index) */
} acta__wobj;

void acta__wobj_free(acta__wobj *w);
void acta__wobj_clear(acta__wobj *w);

/* Resolve one object as of the visible prefix [1..upto] (the
 * epoch snapshot + the live window; upto >= a->base). Returns 1
 * present, 0 absent, -1 the prefix is folded away (upto < base).
 * Fields borrowed? NO — out receives owned copies. */
int acta__world_at(const acta *a, acta_obj_id id, acta_seq upto,
                   acta__wobj *out);

/* The provisional resolution: the visible present + the open
 * turn's buffered acts (the PRESENTED world — what settle and
 * frame build against). Same returns. */
int acta__world_prov(const acta *a, acta_obj_id id, acta__wobj *out);

/* The world's membership stamp: the seq of the last visible
 * create/erase (provisional: + the turn's buffered create/erase
 * count). Enumerating is a dependency on this. */
acta_seq acta__member_stamp(const acta *a, int provisional);

/* The vocabulary lookup (K4): the type def, or NULL. */
const acta_type_def *acta__type_find(const acta *a, const char *type);

/* Restore resync: raise the mint past every world.create id in
 * the VISIBLE prefix (restored identity must not collide). */
void acta__world_resync_mint(acta *a);

/* K3: the settle faces live in settle.c (frame_end calls the
 * first; acta_close calls the second). */
size_t acta__settle_frame(acta *a);
void   acta__close_settle(acta *a);

/* The world at upto as a full map (compaction's snapshot: the
 * epoch carries the world IN MEMORY; the archive keeps the text).
 * Takes ownership of *out on success. */
int acta__world_snapshot(const acta *a, acta_seq upto,
                         acta__wobj **out, size_t *nout);



/* the turn's buffered act and the turn itself (ADR-0114, K2) —
 * shared by world.c (owner) and settle.c (the reader enumerates
 * the turn's buffered creates) */
typedef enum { TACT_CREATE = 0, TACT_ACT, TACT_ERASE } tact_kind;

typedef struct {
    tact_kind   kind;
    acta_obj_id id;      /* the target; creates: the minted id */
    char       *verb;    /* owned; acts only */
    char       *type;    /* owned; creates only */
    char       *fields; /* owned */
} tact;

struct acta_turn {
    acta         *a;
    acta_actor    who;
    acta_seq     base;          /* the visible present's seq at open */
    acta_obj_id  *reads;        /* the read-set (deduped, in order) */
    size_t        nreads, capreads;
    tact         *acts;         /* the buffered acts, in order */
    size_t        nacts, capacts;
    acta_obj_id  *created;      /* ids minted by buffered creates */
    size_t        ncreated, capcreated;
    int           status;       /* acta_turn_status_val */
    acta_obj_id  *conflicts;    /* filled at validation */
    size_t        nconflicts, capconflicts;
    acta__wobj    scratch;      /* the borrow discipline's storage */
};

struct acta {
    char        *name;
    acta_rec    *entries;   /* physical array; seq s lives at [s-1-base] */
    size_t       n, cap;    /* n = head SEQ (dense from 1); cap = physical */
    size_t       cursor;    /* visible head seq: entries [1..cursor]      */
    size_t       base;      /* folded acts (ADR-0100): seqs [1..base] are
                             * the epoch; live records are [base+1..n].
                             * 0 = never compacted (the pure append form) */
    acta_rec     epoch;     /* the fold's single marker record (valid when
                             * base > 0): kind "acta.compact", seq = base,
                             * no just (why-chains end at it honestly) */
    size_t       nsegments; /* compaction count (ADR-0100): how many
                             * segments the epoch merges; the payload
                             * reports it */
    acta_buf     dump;      /* acta_dump's buffer                     */
    char        *cp_scratch; /* acta_checkpoint_recorded's borrowed
                              * text (stable until the next call — the
                              * same discipline as the dump buffer) */

    /* law 3: behaviors registered on this session */
    acta_behavior **behaviors;
    size_t          nbeh, capbeh;
    int             samples_this_frame;   /* law 4's trace.sampled */

    /* law 5: the last committed frame */
    acta_node **frame_nodes;   /* flat array of the LAST frame's nodes */
    size_t      nframe, capframe;
    acta_buf    serialized;    /* the canonical bytes (the frame entry
                                * payload's tree section points here) */
    acta_trace  trace;         /* the last frame's readout */
    acta_node  *building;      /* non-NULL between begin/end */

    /* law 4: the per-frame signature tables (ADR-0108) — the
     * cursor-scoped diff's bases. One table per present.frame entry
     * the kernel itself built (sorted rows, owned path copies);
     * the base lookup serves the last table inside the VISIBLE
     * prefix (base < seq <= cursor). Opaque here; present.c owns
     * the layout, the storage, and the teardown. */
    struct acta_fsig *fsigs;
    size_t            nfsig, capfsig;

    /* law 6: mounts (machine, path) — the declared affordances */
    struct acta_mount {
        acta_interactor *m;
        char            *path;
    } *mounts;
    size_t nmount, capmount;

    acta_interactor **interactors;   /* registry for close() */
    size_t            ninter, capinter;

    acta_protocol **protocols;       /* registry for close() */
    size_t          nproto, capproto;
    /* the world session (ADR-0114): K1-K4 above the ledger */
    struct acta_turn *open_turn;    /* K2: the ONE turn in flight */
    struct acta_turn *turn_free;    /* K2: the turn object, reused
                                      * (session-scoped: one live
                                      * instance, reset at open) */
    acta__wobj   wscratch;          /* K1: world_type/fields borrow
                                      * storage (the dump's own
                                      * buffer discipline) */
    acta__wobj   *world_epoch;      /* K1: the fold's world snapshot
                                      * (compaction hands the world to
                                      * the epoch; the archive still
                                      * holds the entries as text) */
    size_t        n_world_epoch;
    acta_obj_id   next_obj_id;       /* K1: the mint; never rewound */
    acta_type_def *types;            /* K4: the vocabulary (type names
                                      * copied; verb tables borrowed) */
    size_t        ntypes, captypes;
    acta_derive **derives;           /* K3: registered derived values */
    size_t        nder, capder;
    size_t        settle_gen;         /* K3: settle generation (the
                                       * at-most-once clock) */
};

/* ---- core.c faces (used by the derived files) ---- */

/* The single gate, internal convenience: commits with meta built from
 * explicit fields (NULLs allowed); payload_json may be NULL. */
acta_seq acta__commit(acta *a, const char *kind, const char *payload_json,
                      const acta_seq *just, int njust, acta_actor who,
                      const char *machine, const char *on,
                      const char *from, const char *to);

/* The machine's visible state: fold the prefix for the last entry
 * whose meta.machine == name; return its meta.to (or initial_state
 * when none). Borrowed pointer into the entry array. */
const char *acta__machine_state(const acta *a, const char *name,
                                const char *initial_state);

/* The seq of the last visible entry whose meta.machine == name
 * (0 when none) — compaction's orphan guard reads it (ADR-0100). */
acta_seq acta__machine_last(const acta *a, const char *name);

/* Compaction's live-machinery guards (ADR-0100): may the prefix up
 * to `floor` be folded without orphaning a registered machine (its
 * last transition) or a protocol handle (its open entry)? Each
 * lives in the file that owns the struct it reads. */
bool acta__machines_foldable(const acta *a, acta_seq floor);
bool acta__protocols_foldable(const acta *a, acta_seq floor);

/* Is there, in [open_seq..cursor], a protocol.complete/cancel entry
 * whose just[0] == open_seq? (the closure pointer walk) */
bool acta__protocol_closed(const acta *a, acta_seq open_seq);

/* The handle's promise identity (its open entry's seq) — the
 * checkpoint digest reads it (ADR-0107). */
acta_seq acta__protocol_open_seq(const acta_protocol *p);

/* The interactor registry walk (ADR-0107's digest reads the
 * machinery the compaction guard protects): borrowed name/state
 * pairs in registration order; the struct stays private to
 * present.c. state folds through acta__machine_state — the
 * digest claims what dispatch would see, nothing cached. */
size_t acta__interactor_count(const acta *a);
const char *acta__interactor_name(const acta *a, size_t i);
const char *acta__interactor_state(const acta *a, size_t i);

/* The protocol registry walk (the same digest discipline): name in
 * registration order; identity and openness via
 * acta__protocol_open_seq / acta_protocol_is_open. */
size_t acta__protocol_count(const acta *a);
const char *acta__protocol_name(const acta *a, size_t i);

/* The payload's string value for key (first occurrence, the span
 * between the quotes, borrowed; NULL when absent) — the writers'
 * inverse scanner, shared by restore's meta reconstruction and
 * protocol.c's adopt (ADR-0105). len_out may be NULL. */
const char *acta__payload_value(const char *payload, const char *key,
                                size_t *len_out);

/* close faces (called by acta_close in registration order) */
void acta__close_present(acta *a);   /* trees, serialized, mounts,
                                      * interactors */
void acta__close_behavior(acta *a);  /* the behavior registry */
void acta__close_protocol(acta *a);  /* the protocol registry */
void acta__close_settle(acta *a);  /* the derives (ADR-0114, K3) */
void acta__close_world(acta *a);   /* the turn, the epoch snapshot,
                                      * the vocabulary (ADR-0114, K1/K2/K4) */

#endif /* PLANEX_ACTA_INTERNAL_H */
