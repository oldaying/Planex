/*
 * world.h — the world kernel (ADR-0097): state ≡ fold over an attested
 * history of acts.
 *
 * THE NAME. The kernel's name carries its thesis: the interface is a
 * world, the world is a ledger (ADR-0115). The name the ledger had
 * through v0.19.0 — Acta, Latin for "things done" (the Acta Diurna,
 * Rome 59 BC, history's first public daily record of acts) — is
 * historical vocabulary now; its etymology lives in the glossary's
 * Acta entry. The thesis the name serves is unchanged:
 *
 *   A UI is the coupling between two asymmetric systems — a slow
 *   intentional system (~10 bits/s; Zheng & Meister, Neuron
 *   113(2):192-204, 2025) and a fast computational system — and the
 *   only medium the coupling has is a history of acts both sides have
 *   confirmed. State ≡ fold over that history.
 *
 * The route is named, not lettered. It is not "Path D": it exits the
 * A/B/C taxonomy (component tree / immediate mode / constraint graph)
 * because those are answers to "how to build widgets"; world starts
 * one question lower, at "what is a UI", and derives the mechanisms.
 * See docs/concepts/canonical/2026-12-27-world-route.md.
 *
 * THE EIGHT LAWS (each with its alternatives table in the route doc;
 * each law's API group is marked [L1]..[L8] below):
 *
 *   L1 TICK      one causal order. Every entry's identity IS its
 *                logical instant; there is no second time source.
 *                (Lustre/Esterel's lesson: order suffices; a second
 *                clock corrupts.) wall_ms is display-only.
 *   L2 WORLD      the ledger is the single truth. Append-only; state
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
 *                object (world_command); interaction behaviors are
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
 * Ownership: a world owns everything created through it (behaviors,
 * interactors, protocols, frames, entries). world_close frees all.
 * Single-threaded by contract (same as the band kernel before it).
 * Zero external dependencies. C17.
 *
 * Status: v0.28.4 — the architecture face (v9 architecture line,
 * ADR-0097/0098: world is the kernel; the legacy band-kernel line is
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
 * (tests/fuzz_world.c): random API interleavings against the twin-
 * session determinism oracle and seven invariants, nightly.
 * v0.13.2 (ADR-0102): the window leg, leg 1 — X11 as the pixel
 * channel's first platform consumer (examples/world_window.c; the
 * kernel stays dependency-free — no API change).
 * v0.14.0 (ADR-0103): the restore leg — law 2's persistence
 * half. world_restore replays an archive (canonical dump lines,
 * stitched in order) into the session through the single gate;
 * the gate gains the ledger's text invariants (kinds are one
 * line without '|', payloads are one line, the epoch's kind is
 * reserved) so the dump stays a total round-trip format.
 * v0.19.0 (ADR-0114): the world session — the ledger grows its
 * noun. K1 the world of objects (kernel-minted identity, the
 * world a fold, compaction carries the epoch's world snapshot
 * in memory, restore resyncs the mint); K2 the turn (an
 * optimistic transaction: buffered acts, stale reads refuse at
 * commit, conflicts queryable, force overrides, abort leaves
 * nothing); K3 settlement (the tracked reader, at most once per
 * settle, the value-stamp cutoff, cycles refused loudly,
 * frame_end settles FIRST); K4 the vocabulary (verbs belong to
 * types, affordance a function of current fields, the gate
 * enforces at act time, no second store).
 * v0.20.0 (ADR-0115): the kernel takes its thesis's name — Acta
 * becomes World (the mechanical map: the type, every prefix, the
 * files; the epoch marker's kind acta.compact -> world.epoch —
 * the one wire string the old name owned; restore never parsed
 * it).
 * v0.20.1 (ADR-0116): the campaign's world vocabulary — the fuzz
 * harness draws the world session's ops (K1-K4) and feeds the
 * fold's parser adversarial raw payloads; invariants I10/I11.
 * v0.21.0 (ADR-0117): the projection — the world presents
 * itself. world_node_object binds a frame node to an object id;
 * at frame_end, after settle, the type def's present fn fills the
 * node from the object's fields at the PRESENTED revision (the
 * visible present + the open turn's buffered acts): the shown
 * object IS the acted object, by construction; an object absent
 * at the revision leaves the frame (K5).
 * v0.21.1 (ADR-0118): the consistency audit — world_frame_audit
 * counts the picture's violations (ghosts: object nodes whose id
 * left the presented world; withdrawn provenance: a picture whose
 * frame entry is no longer visible) — the book's verification
 * clause, executable.
 * v0.21.2 (ADR-0119): the compaction guard's turn arm — a fold
 * past an open turn's base is refused (the read-set's baseline
 * must stay answerable); a floor at or below the base folds
 * freely (the epoch's world snapshot answers it).
 * v0.21.3 (ADR-0120): the campaign's derive chain — a second
 * derive reads the first through the tracked reader; invariant
 * I12 (the chain's value twin-agrees, composes, and is clean
 * after settle). Zero kernel lines.
 * v0.22.0 (ADR-0121): the verification census — the coverage union
 * and its floors gate; thirty-three laws for the faces no asset had
 * called (world_type, the turn's erase and affordances, the
 * reader's has/stamp, the serializer's escape table, the composite
 * table walked whole, the public commit's header); the composite
 * face's diacritics move to the cell's top row (Ë's dieresis was
 * hidden by E's bar). The battery: 239 laws.
 * v0.22.1 (ADR-0122): the fault battery — every allocation-failure
 * arm a scenario; the refusal is total (a refused operation leaves
 * the world byte-identical; a commit that fails mid-flush lands
 * nothing; a dependency the allocator could not record leaves the
 * derive dirty; an open promise is recorded only after its handle
 * is registered). No API change.
 * v0.22.2: the audit's own fixes — the legacy archive tag
 * legacy-band-kernel-2026-12-28 created for real (ADR-0098's
 * checklist promised it; it never existed), the version triplet
 * resynced with PLANEX_VERSION, the fault battery's LSan probe made
 * portable to compilers without __has_feature, the battery's verdict
 * line printed once. No API change.
 * v0.22.3: the doc gate's own blind spot, closed — check 7 read
 * only three exact phrasings, and the architecture page's law
 * count and the API reference's function count drifted under it.
 * The gate now reads every count claim (laws and public
 * functions), the census carries the public-function count, and
 * every public declaration must be named by the API reference;
 * the two pages restated. No API change.
 * v0.28.4: the functional verdict — the ontology question
 * ruled out (it accepts everything, discriminates nothing);
 * PDS v3 computes its set from the functions real readers
 * need: world.h as the single spec source (api.md generated,
 * the SQLite inversion), REPRODUCE.md as one-page access to
 * the existing evidence, executable examples — 3 mechanisms and
 * 1 rule, no ledger, no stamps, no quarterly audit. Two
 * confirmed defects fixed en route: the golden normalization
 * regex now word-bounded; three unreferenced legacy-line
 * scripts retired. No API change.
 * v0.28.3: the third documentation survey and PDS v2, the
 * from-zero redesign — the primary definition (a document is
 * evidence in support of a fact), five necessary conditions, six
 * mechanisms through the four gates; v1 superseded. No API change.
 * v0.28.2: the second documentation survey, taken outside the
 * project (HARKing and preregistration, Registered Reports, Toulmin,
 * ISO 15489, W3C PROV, GRADE, FAIR); the v1 proposal marked undecided
 * — canonical pages are attestations, not projections. No API change.
 * v0.28.1: the documentation-system survey (a research record,
 * 24 sources read in full) and the documentation-system proposal
 * (a speculation — records / claims / views, a claims ledger, executable
 * doc examples, ADR v2; awaiting the owner's ruling). No API change.
 * v0.28.0 (ADR-0135): the derivation is a canonical document —
 * the first principle stated in full (the primary definition, the human
 * constants, five necessary conditions, three mechanisms and four laws
 * through four hard gates, the formula, how to do UI, the refused
 * candidates, the evidence ledger), its 2026-12-28 record kept verbatim
 * in research/. No API change, no kernel change.
 * v0.27.1 (ADR-0134): the record and the door — the changelog
 * cut per version and dated (every landed leg under its own section;
 * Unreleased stays empty), the retired line's record and migration
 * guide in history/, the README's version wall replaced by pointers,
 * and scripts/bump_version.sh moving the release and every stamp
 * together. No API change, no kernel change.
 * v0.27.0 (ADR-0133): the live docs describe the shipping line —
 * the retired line's position papers, roadmaps, corpus and usage
 * guides leave canonical/, state/, reference/, how-to/ and
 * speculation/ for history/ (167 links re-based); the FAQ, the
 * tutorial and the undo/redo recipe speak the world kernel; the
 * live-line gate (three rules, synthetic-proven) keeps it so.
 * No API change, no kernel change.
 * v0.26.0 (ADR-0131): the research charter — the project's
 * positioning made explicit: a research project, UI essence
 * derivation as the first principle (what a UI is; how to do
 * UI), this library kept as the proof instrument, not a product;
 * legs admitted by the essence question they settle. Docs and
 * one figurehead list only — no API change, no kernel change.
 * v0.25.3 (ADR-0130): the access tour — the semantics channel's
 * AT-SPI2 bridge over GDBus: the mapping tables (role/state ->
 * AT-SPI ids from at-spi2-core's published Accessible.xml), the
 * org.a11y.Bus discovery flow on a real session bus, the Accessible
 * method surface on a real private accessibility bus — and the
 * read-back oracle: the a11y tree, walked from the root, IS the
 * kernel's semantics snapshot (roles, names, states, tree order).
 * Under dbus-run-session in CI; the kernel untouched.
 * v0.25.2 (ADR-0129): the density tour — the delivery half at
 * an explicit scale, END TO END: a 640x480 device raster at 2/1,
 * MIT-SHM blits, damage-region updates mapped logical->device with
 * the covering slack, and a read-back oracle (XGetImage) proving
 * the X server's framebuffer IS the kernel's raster, every pixel
 * of every step. Under Xvfb in CI; the kernel untouched.
 * v0.25.1 (ADR-0128): the type tour — the engine contract's
 * first REAL consumer: FreeType+HarfBuzz over the committed
 * Spleen 8x16 BDF (BSD-2-Clause, examples/fonts/), golden-pinned
 * where the libraries exist (a bitmap font's bytes are copied,
 * never re-derived — deterministic across FreeType versions).
 * The consumer half of ADR-0127's residual begins to close; no
 * API change, no kernel change — the example leg (ADR-0102's
 * pattern).
 * v0.25.0 (ADR-0127): the text engine contract — the shaping
 * half as an INJECTED consumer engine: world_text_engine
 * (font_for/shape/metrics/rasterize, 26.6 device pixels, a8
 * alpha) attaches to a caller-owned raster by
 * world_raster_set_engine; the built-in 8x16 face is the fallback
 * (detach renders it byte-identically, no residue); the glyph
 * scratch is a derived artifact, zeroed at attach.
 * v0.24.0 (ADR-0126): the text positions — the kernel's canonical
 * text unit is the extended grapheme cluster (UAX #29): cluster
 * next/prev/is_boundary over UTF-8 byte offsets, pure functions on
 * any buffer; the property table is GENERATED from the Unicode
 * UCD (16.0.0, committed fixtures, world_text_unicode_version).
 * The UTF-8 decoder is unified behind the positions (the raster's
 * private copy moved house). New API group — minor bump.
 * v0.23.2 (ADR-0125): the raster at an explicit scale — the
 * pixels are DEVICE pixels, the tree's geometry stays LOGICAL,
 * world_raster_new_scaled(num/den) joins the face; every
 * geometric edge maps by ceil(edge*s), the containment law scaled.
 * v0.23.1 (ADR-0124): the staged write — composition as a turn:
 * world_turn_stage replaces one object's provisional fields
 * wholesale (a preedit), lands exactly one act at commit, and
 * refuses the mixed forms. No other change.
 * v0.23.0 (ADR-0123): the semantics channel — law 5's non-visual
 * half finally exists: a semantics snapshot derived from the
 * committed frame (world_semantics; name/role/text/value/rect/
 * object/states, a closed WORLD_STATE_* vocabulary), the change
 * stream as law 4's readout expressed in paths (world_sem_changes),
 * and the affordance query on a snapshot row (world_sem_actions).
 * A pure projection — no second tree, the world untouched.
 */
#ifndef PLANEX_WORLD_H
#define PLANEX_WORLD_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/* The version triple (the glossary's "Applies to" pairs with this
 * define — check_doc_freshness's version pairing; the single place
 * the shipping version lives since ADR-0098 retired planex.h). */
#define PLANEX_VERSION_MAJOR 0
#define PLANEX_VERSION_MINOR 28
#define PLANEX_VERSION_PATCH 4
#define PLANEX_VERSION "0.28.4"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Law 1: one time source -------------------------------------
 * world_seq IS the logical instant (the tick). Entries get dense
 * 1..n identities; "now" is the cursor's entry. There is no other
 * clock with causal meaning; wall_ms on the entry struct is display
 * metadata only and never appears in world_dump (the determinism
 * contract). */
typedef long long world_seq;
typedef long long world_tick;           /* same value space, second
                                        * name for the instant role */

typedef enum { WORLD_HUMAN = 0, WORLD_MACHINE = 1 } world_actor;

/* The typed header an entry may carry (law 6/7 machinery): folds
 * read these struct fields directly — no payload parsing anywhere.
 * All pointers are borrowed at commit time and copied internally. */
typedef struct {
    const char *machine;   /* which behavior machine / protocol */
    const char *on;        /* which presentation object (path) */
    const char *from;      /* transition source state */
    const char *to;        /* transition target state */
} world_meta;

typedef struct {
    world_seq     seq;      /* == its tick (law 1) */
    const char  *kind;     /* borrowed from the kernel's copy */
    const char  *payload;  /* canonical JSON text (kernel-owned) */
    const world_seq *just;  /* justification pointers (kernel copy) */
    int          njust;
    world_actor   actor;
    double       wall_ms;  /* DISPLAY-ONLY (never causal, never dumped) */
    world_meta    meta;     /* typed header (fields may be NULL) */
} world_entry;

typedef struct world            world;
typedef struct world_behavior   world_behavior;
typedef struct world_node       world_node;
typedef struct world_interactor world_interactor;
typedef struct world_protocol   world_protocol;
typedef struct world_derive     world_derive;   /* K3's registered value
                                               * (ADR-0114); the layout
                                               * is settle.c's own */

/* ---- Law 8: the human contract ---------------------------------- */
typedef struct {
    int cycle_ms;            /* 70  — cognitive cycle (MHP 1983) */
    int perceptual_ms;       /* 100 — perceptual cycle (MHP 1983) */
    int motor_ms;            /* 70  — motor cycle (MHP 1983) */
    int attention_ms;        /* 7000 — WM decay half-life (MHP 1983) */
    int wm_chunks;           /* 4   — Cowan's correction (2001) */
    int human_bits_per_sec;  /* 10  — Zheng & Meister (2025) */
} world_constants;
extern const world_constants WORLD_CONSTANTS;

typedef enum {
    WORLD_LOD_STALE = 0,      /* over 4x budget: drop the frame */
    WORLD_LOD_SKELETAL = 1,   /* within 4x: bare structure */
    WORLD_LOD_REDUCED = 2,    /* within 2x: degraded detail */
    WORLD_LOD_FULL = 3        /* within budget */
} world_lod;
/* The frame-budget ladder: which rung a frame of cost_ms earns under
 * budget_ms. Frame budgets derive from WORLD_CONSTANTS, not magic. */
world_lod world_budget_decide(double budget_ms, double cost_ms);

/* ---- Law 4: the propagation readout ----------------------------- */

/* The damage region list's cap (ADR-0110): the trace carries at
 * most this many merged rectangles — the honest frugality bound
 * (a damage list that grew with the tree would be a second tree).
 * Over the cap, the closest pair merges; the union box is always
 * exact. */
#define WORLD_DAMAGE_MAX 8

typedef struct {
    world_tick from;      /* tick of the previous frame (0 if first) */
    world_tick to;        /* tick of this frame's entry */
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
     * world_raster_render_region. */
    double damage_x, damage_y, damage_w, damage_h;
    bool   has_damage;
    /* L4's WHERE, at region granularity (ADR-0110): the owed ink
     * as a MERGED LIST of up to WORLD_DAMAGE_MAX rectangles — two
     * disjoint changes stay two regions (the channel re-renders
     * each box) instead of one over-wide bounding box. damage_x/
     * y/w/h remain the UNION of the regions (the blit's one-box
     * convenience, unchanged since ADR-0106). Regions merge when
     * they overlap or touch; over the cap, the closest pair merges
     * (smallest union-area increase). nregions == 0 exactly when
     * has_damage is false. */
    int nregions;
    double regions[WORLD_DAMAGE_MAX][4];   /* [i] = x, y, w, h */
} world_trace;

/* ---- Law 2: the world (ledger + cursor + fold) -------------------- */

/* Open a session. The name is display metadata (logs, dumps). */
world *world_open(const char *name);
void  world_close(world *a);

/* THE single mutation gate of the whole kernel. Every state change —
 * app acts, commands, behavior commits, frames, transitions, protocol
 * steps — goes through this one function (the law the band kernel
 * taught: one gate, everything auditable). Appends one entry; returns
 * its seq (== its tick), or 0 on rejection:
 *   - NULL world/kind;
 *   - a justification pointer outside [1, head] (justifications are
 *     backward-only: an act may cite only what is already history).
 * If the cursor sits left of the head (an undone present), the new
 * act TRUNCATES the unconfirmed tail — one history, never two. */
world_seq world_commit(world *a, const char *kind, const char *payload_json,
                     const world_seq *just, int njust, world_actor who,
                     const world_meta *meta);

/* now == the cursor's seq (0 before the first act). head == the same:
 * the visible present's last entry (the invisible physical tail is
 * reachable only by redo). */
world_tick world_now(const world *a);
world_seq  world_head(const world *a);
size_t    world_len(const world *a);          /* visible entries */
const world_entry *world_at(const world *a, world_seq s);  /* NULL if
                              s outside [1, cursor] — the present
                              cannot see the unconfirmed tail */

typedef void (*world_fold_fn)(void *acc, const world_entry *e);
/* Fold the visible prefix [1..cursor] in causal order. This is the
 * state definition: state ≡ world_fold(a). */
void world_fold(const world *a, world_fold_fn fn, void *acc);

/* The justification chain of s, oldest first (transitive justs).
 * Returns the count written (capped at max). All chains stay inside
 * the visible prefix: justifications point backward only. */
size_t world_why(const world *a, world_seq s, world_seq *chain, size_t max);

world_seq world_undo(world *a);         /* cursor left; 0 if at 0 */
world_seq world_redo(world *a);         /* cursor right; 0 if at head */
bool world_can_undo(const world *a);
bool world_can_redo(const world *a);

/* Canonical dump of the visible ledger: one line per entry
 * ("seq|tick|actor|kind|just=[..]|payload"), wall_ms deliberately
 * absent (the determinism contract's ground truth). Kernel-owned
 * buffer, valid until the next world_dump on the same world. After
 * compaction the folded prefix is ONE "world.epoch" line (the
 * epoch marker claiming the range's last seq). */
const char *world_dump(world *a);

/* ---- Law 2, memory management: compaction (ADR-0100) ------------- */

/* Fold the confirmed prefix [1..head-keep] into the epoch — ONE
 * "world.epoch" marker record — keeping the newest `keep` entries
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
 * line format world_dump prints, true seqs, stitchable in order
 * across repeated compactions. NULL archive_out = the caller
 * explicitly declines the archive; the epoch's payload still
 * records the segment's FNV-1a (verifiable against the text, the
 * same hash family the kernel's signatures use).
 *
 * The registered cost: the fold is the undo floor — world_undo
 * stops at the epoch (the folded past is one atomic record); the
 * caller that needs it back reads its archive. */
world_seq world_compact(world *a, size_t keep,
                      const char *checkpoint_json,
                      char **archive_out);

/* The compaction floor: the number of folded acts (0 = never
 * compacted). world_undo cannot go below it. */
world_seq world_floor(const world *a);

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
 * world_dispatch would read, the openness world_protocol_is_open
 * answers, nothing cached, nothing app-shaped. What the digest is
 * NOT: a substitute for the app's own checkpoint (the app's state
 * domain is the app's; world_compact's checkpoint_json still rides
 * the marker verbatim). */
char *world_checkpoint(const world *a);

/* The epoch marker's recorded checkpoint text (kernel-owned
 * buffer, valid until the next call on the same world). NULL when
 * the session was never compacted or the fold recorded no
 * checkpoint (the caller declined; the marker's "null"). A
 * CALLER-supplied checkpoint comes back verbatim — the kernel
 * records it, it does not vouch for it. */
const char *world_checkpoint_recorded(const world *a);

/* True iff the recorded checkpoint is a kernel digest that still
 * describes the visible state (the recomputed digest equals the
 * recorded text). True right after world_compact_k (the compaction
 * law, CHECKED: the fold changed nothing the digest reads — the
 * guards keep every input invariant); true after a faithful
 * restore of the fold-time archive with the machinery re-attached;
 * false once the session commits past the folded state, and false
 * for caller-supplied or declined checkpoints. */
bool world_checkpoint_certified(const world *a);

/* Compaction whose checkpoint is the kernel digest — the certified
 * leg: the same fold, the same archive, with a checkpoint the
 * kernel can vouch for end-to-end (digest at fold time == digest
 * recomputed after == digest of the restored archive). Same
 * contract and preconditions as world_compact. */
world_seq world_compact_k(world *a, size_t keep, char **archive_out);

/* ---- Law 2, persistence: restore (ADR-0103) -------------------- */

/* Replay an ARCHIVE — canonical dump lines, the same format
 * world_dump prints and world_compact hands out (stitch the segments
 * in order; the format is "seq|tick|actor|kind|just=[..]|payload",
 * one line per entry, payload to end of line) — into the session
 * THROUGH THE SINGLE GATE: every restored entry is a real entry,
 * assigned the seq the archive claims, auditable, undoable,
 * re-dumpable. There is no bulk back door and no identity
 * forging: the parser refuses a first seq that is not head+1 (a
 * gap, a restart, a foreign history), a tick that disagrees with
 * its seq (L1: a forged instant is a second clock), an epoch line
 * (kind "world.epoch" — a compacted DUMP is not a stitched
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
 * frame's projection (world_serialize/world_hit/the raster still
 * answer the session's last BUILT frame until the next
 * world_frame_end), behavior objects, mounts, and protocol
 * handles — history is the medium; projections and live objects
 * are re-derived by the caller. Protocol handles re-attach by
 * adoption (world_protocol_adopt, ADR-0105): the open/closed FOLD
 * restore rebuilds IS the promise; adopt wraps it in a handle. */
long world_restore(world *a, const char *archive_text);

/* ---- Law 3: behaviors (sampled state) ---------------------------- */

/* A pure function of the tick. fn(ctx, t) must be deterministic:
 * same tick, same value — that is the purity the law battery pins. */
typedef double (*world_sample_fn)(void *ctx, world_tick t);

world_behavior *world_behavior_new(world *a, const char *name,
                                 world_sample_fn fn, void *ctx);
/* Evaluate at "now". Writes NO entry (the sampling law: sampled
 * state is not history). Counts toward this frame's trace.sampled. */
double world_behavior_sample(const world_behavior *b);
/* Commit a value to history: exactly one "behavior.commit" entry
 * {"name":...,"value":...}. Returns its seq. */
world_seq world_behavior_commit(world_behavior *b, double value);

/* ---- Law 4: the trace readout of the last frame ------------------ */
const world_trace *world_trace_last(const world *a);   /* NULL if none */

/* ---- Law 5: the presentation tree -------------------------------- */

/* Begin a frame build. Discards the previous frame's nodes (the tree
 * is a projection, rebuildable by law; identity is the PATH, which
 * survives rebuilds). Returns the root node ("app" role). */
world_node *world_frame_begin(world *a);
world_node *world_node_child(world_node *parent, const char *role,
                           const char *name);
/* Declarative content setters (each call replaces that field). */
void world_node_text(world_node *n, const char *text);
void world_node_value(world_node *n, double value);
void world_node_rect(world_node *n, double x, double y, double w, double h);
void world_node_flag(world_node *n, const char *key, const char *value);

/* End the frame: compute the repair readout vs the previous frame
 * (law 4), serialize the tree to canonical bytes, and commit exactly
 * ONE "present.frame" entry whose payload embeds both — the frame is
 * an act of the machine, part of the shared history (what was shown
 * is replayable). The entry's just = (the head at frame_begin):
 * "this frame is justified by the prefix it projected". Returns the
 * entry's seq. */
world_seq world_frame_end(world *a);

/* The canonical serialization of the last committed frame —
 * byte-identical to that frame entry's payload tree section (the
 * no-drift law: one render function behind every channel). */
const char *world_serialize(const world *a);

/* Typed hit: deepest node whose rect contains (x,y); later siblings
 * win ties (paint order). NULL on miss. Borrowed until the next
 * frame_begin. */
const world_node *world_hit(const world *a, double x, double y);
/* The node's identity path, borrowed ("/app/row/btn-inc" style). */
const char *world_node_path(const world_node *n);

/* The world session's object identity (K1): declared early — the
 * semantics channel (below) and K1 both name it. 1.. kernel-minted;
 * NEVER reused. */
typedef long long world_obj_id;

/* ---- Law 5, the semantics channel (ADR-0123): the non-visual
 * half of "one tree, every channel" ------------------------------- */

/* The channel derives its semantics from the committed frame — the
 * same bytes every other channel reads. Nothing new enters the
 * world; the snapshot is a projection, not a store (the same law
 * the raster obeys): L5's declared-semantics rule says the channel
 * invents nothing that is not in the frame.
 *
 * The closed STATE vocabulary: a state is a node flag whose KEY is
 * one of these (the value is not interpreted — presence declares
 * the state). A key outside the list stays a plain flag: the
 * vocabulary is closed by law, so the mapping table a platform
 * adapter needs is data, not kernel state. */
#define WORLD_STATE_CHECKED   (1u << 0)   /* flag "checked"  */
#define WORLD_STATE_SELECTED  (1u << 1)   /* flag "selected" */
#define WORLD_STATE_EXPANDED  (1u << 2)   /* flag "expanded" */
#define WORLD_STATE_DISABLED  (1u << 3)   /* flag "disabled" */
#define WORLD_STATE_BUSY      (1u << 4)   /* flag "busy"     */
#define WORLD_STATE_FOCUSED   (1u << 5)   /* flag "focused" */
#define WORLD_STATE_READONLY  (1u << 6)   /* flag "readonly" */
#define WORLD_STATE_INVALID   (1u << 7)   /* flag "invalid"  */
#define WORLD_STATE_REQUIRED  (1u << 8)   /* flag "required" */
#define WORLD_STATE_PRESSED   (1u << 9)   /* flag "pressed"  */

/* One snapshot row. Every string is owned by the snapshot; the
 * object binding (K5) is carried because the ACTION queries need
 * it — the frame's own serialization does not carry object ids,
 * so this field is pinned by its own law, not the byte-equality
 * law. parent is the row's index in the snapshot (-1 for the
 * root): the tree a platform adapter walks. */
typedef struct {
    const char *path;      /* identity — survives rebuilds */
    const char *role;
    const char *name;      /* the "label" flag when present, else the text */
    const char *text;      /* NULL when the node carries none */
    double      value;     /* valid when has_value */
    bool        has_value;
    double      x, y, w, h;/* valid when has_rect */
    bool        has_rect;
    world_obj_id object;   /* 0 = a plain node; >0 presents this object */
    unsigned    states;   /* WORLD_STATE_* bits */
    int         parent;   /* snapshot index, -1 = root */
} world_sem_node;

typedef struct world_sem world_sem;   /* the snapshot; caller owns */

/* The semantics snapshot of the last committed frame: one row per
 * node the frame shows, in tree order (a ghost node left the frame
 * already — the same rule every walk obeys). A pure function of the
 * committed frame: NULL before the first world_frame_end or on
 * allocation failure (either way the world is byte-identical —
 * taking a snapshot mutates nothing). */
world_sem *world_semantics(const world *a);
void       world_sem_free(world_sem *s);
size_t     world_sem_count(const world_sem *s);
const world_sem_node *world_sem_at(const world_sem *s, size_t i);

/* The snapshot's canonical text: one JSON line per node, the fields
 * the channel carries, deterministic (goldens and diffs ride these
 * bytes — the same discipline as world_dump/world_serialize). The
 * call builds the text into the snapshot's own buffer: valid until
 * the next serialize call on it or its free; a rebuild is
 * byte-identical. NULL on allocation failure (the rows intact). */
const char *world_sem_serialize(world_sem *s);

/* The change stream: the last frame's repair readout expressed as
 * paths. The stream IS law 4's readout — the same pair of frame
 * tables the readout was computed against, diffed by path: the
 * added/removed/changed counts equal world_trace_last's fields by
 * law. When the base table is gone (compaction folded it, or undo
 * moved the cursor past it) the stream is empty — the same residual
 * A8 records for the readout itself. Entries are written to out (up
 * to max); paths are kernel-owned copies, borrowed until the next
 * world_sem_changes call on this world. Returns the total count
 * (may exceed max); 0 when the stream is empty or allocation
 * failed (the world untouched either way). */
typedef enum {
    WORLD_SEM_ADDED, WORLD_SEM_REMOVED, WORLD_SEM_CHANGED
} world_sem_change_kind;
typedef struct {
    const char *path;
    world_sem_change_kind kind;
} world_sem_change;
size_t world_sem_changes(const world *a, world_sem_change *out,
                         size_t max);

/* What the row's object affords NOW — K4's fold, never a copy:
 * world_sem_actions == world_affordances(object) for an object row,
 * 0 for a plain row (no object, no actions). Verbs are borrowed
 * from the type's table, as world_affordances' are. */
size_t world_sem_actions(const world *a, const world_sem_node *n,
                         const char **out, size_t max);

/* ---- Law 5, the pixel channel: the software raster (ADR-0099) --- */

/* The display channel of law 5: a deterministic software raster
 * that projects the SAME committed frame world_serialize renders —
 * one walk over one tree, no second render path, no state of its
 * own (pixels are a projection, never a truth source). Caller
 * owns the raster; nothing in the world knows it exists.
 *
 * ADR-0125 — the raster at an EXPLICIT scale: the pixels are
 * DEVICE pixels, the tree's geometry stays LOGICAL, and the scale
 * is num/den (1/1 is the classic raster — byte-identical). Every
 * geometric edge maps by ceil(edge * s): the containment law
 * SCALED, so what you can hit is what you can see at any scale,
 * adjacent logical rects paint abutting device ranges (ceil is
 * monotone: the shared edge maps to the shared boundary — no
 * seam, no overlap), a 0.5-logical line at 2x is exactly one
 * device pixel, and a 1.0-logical line at 2x is two. The damage
 * box and world_hit stay LOGICAL (the tree's units); the consumer
 * maps the box by *s and expands a device pixel. The region law
 * holds in device pixels: a region render at scale s equals the
 * same-scale full render's region. The text grid derives per
 * font pixel (the 8x16 cell is logical; its blocks abut at any
 * scale). The scale lives on the raster — the acquisition
 * (per window/output: backingScaleFactor, WM_DPICHANGED, the
 * Wayland output scale) and the delivery are the CONSUMER's. */
typedef struct world_raster world_raster;

world_raster *world_raster_new(int width, int height);
world_raster *world_raster_new_scaled(int width, int height,
                                      int num, int den);
void         world_raster_free(world_raster *r);
int          world_raster_width(const world_raster *r);
int          world_raster_height(const world_raster *r);
void         world_raster_scale(const world_raster *r,
                                 int *num, int *den);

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
 *     the same containment world_hit uses, so what you can hit is
 *     what you can see;
 *   - tree order is paint order: later nodes paint over earlier
 *     ones (the same rule the hit tie-break encodes).
 * No frame committed yet -> the white canvas alone. Deterministic:
 * the same frame always renders the same pixels (no wall time, no
 * addresses anywhere in the path — the battery pins this). */
void world_raster_render(const world *a, world_raster *r);

/* Render only the sub-rectangle [x, y, x+w, y+h) of the raster
 * (ADR-0106): the SAME one walk world_raster_render makes, with
 * every write — the canvas clear included — clipped to the region.
 * The region law: inside the region the pixels are identical to a
 * full render (battery-pinned); outside it they are untouched. The
 * damage box (world_trace_last's damage fields) is the natural
 * region: what changed is all that owes ink — the window consumer
 * re-renders and re-blits exactly that. Bounds are clipped to the
 * raster; an empty or negative-extent region repaints nothing. */
void world_raster_render_region(const world *a, world_raster *r,
                               int x, int y, int w, int h);

/* The ladder, wired to the channel (ADR-0110): render the region
 * [x,y,w,h] (the whole canvas if w/h < 0) at the earned rung —
 *   WORLD_LOD_FULL      fills + text (world_raster_render's pixels)
 *   WORLD_LOD_REDUCED   fills + one placeholder bar per text line
 *                      (the bar covers the line's cell extent —
 *                      wireframe honesty: cheaper than glyphs,
 *                      same footprint)
 *   WORLD_LOD_SKELETAL  fills only (bare structure — no text ink)
 *   WORLD_LOD_STALE     nothing (the frame is dropped; the caller
 *                      keeps the last raster — the budget ladder's
 *                      own contract)
 * Subtrees whose bounds miss the region are culled wholesale (the
 * walk is region-shaped, not just the writes). The rung is the
 * CALLER's decision: the app measures cost and budget against
 * WORLD_CONSTANTS and calls world_budget_decide; the kernel stays
 * clock-free (L1 — wall_ms is display-only, and the ladder's
 * inputs are the app's measurements, not the kernel's). */
void world_raster_render_lod(const world *a, world_raster *r,
                            int x, int y, int w, int h, world_lod lod);

/* The frugality probe (ADR-0110): how many nodes the last render
 * walk VISITED (painted or recursed into — a culled subtree's
 * nodes are not visited). The culling law's observable: the full
 * render visits nframe nodes; a region render that misses a
 * subtree visits fewer. Observability for tests and profilers;
 * apps do not need this. */
int world_raster_walked(const world_raster *r);

/* Pixel read (tests, goldens, channels): 0x00RRGGBB. Outside the
 * raster or before any render: the white default (the raster is
 * opaque like a screen; there is no alpha path). */
uint32_t world_raster_pixel(const world_raster *r, int x, int y);

/* ---- L5: the text engine contract (the shaping half, ADR-0127) ---
 *
 * The kernel owns WHERE characters are (the positions half,
 * world_text_*); the GLYPHS — what a character looks like, its
 * advance, its ink — are an INJECTED ENGINE the consumer provides.
 * The contract attaches to a caller-owned RASTER, never to the
 * world: nothing in the world knows text is being shaped (the
 * engine never enters the ledger — a law pins the dump
 * byte-identical). NULL (or a refusing engine) is the built-in
 * 8x16 zero-dependency face, which is the channel's own fallback
 * discipline: detaching an engine leaves no residue — the raster
 * renders the built-in face's pixels again, byte for byte.
 *
 * The engine's whole space is DEVICE pixels: the kernel passes the
 * size as the cell height in device pixels, 26.6 fixed point
 * ((16 << 6) * num / den — the scale's own rule, a law pins the
 * exact value), and every glyph the engine answers is placed on
 * the device grid. The kernel's own geometry — the walk, the
 * cull, world_hit, the damage box — does not move: the same walk
 * visits the same nodes whether the glyphs came from a font or
 * from the built-in face. */

typedef void *world_font;     /* the engine's font handle, opaque */

/* One shaped glyph (shape's answer, in DEVICE pixels):
 *   x_26_6/y_26_6 — the ink box's origin from the pen, 26.6;
 *   w/h           — the ink box's whole-pixel extent (0..256);
 *   adv_26_6      — the pen advance after this glyph, 26.6;
 *   glyph         — the engine's own handle, passed back to
 *                   rasterize verbatim. */
typedef struct {
    void *glyph;
    int   x_26_6, y_26_6;
    int   w, h;
    int   adv_26_6;
} world_glyph;

/* The font's own metrics (metrics' answer; the ascent is the
 * baseline's offset from the line's top — an engine that does not
 * supply metrics gets line height = the size itself, the built-in
 * face's own discipline). All values 26.6 device pixels. */
typedef struct {
    int line_height_26_6;
    int ascent_26_6;
} world_font_metrics;

/* The contract the consumer fulfils (the kernel links nothing):
 *   font_for  — choose a font for this text (the whole node text;
 *               NULL = the built-in face's pixels for it all);
 *   shape     — shape ONE LINE RUN (the kernel splits at '\n': line
 *               breaking is the kernel's layout, the design's own
 *               citation of HarfBuzz's scope) into glyphs, writing
 *               at most `max` into `out`. *n is the glyph count,
 *               *consumed the bytes of the run shaped (<= len; the
 *               kernel calls again from run+consumed when a long
 *               line exceeds the cap — the shaping context break
 *               is the contract's stated approximation). Returns
 *               0 shaped; nonzero = refused, the line draws through
 *               the built-in face (a line the engine cannot shape
 *               is the built-in face's line);
 *   metrics   — optional (NULL = the default above); returns 0
 *               with the line height the engine's text steps at,
 *               nonzero = the default;
 *   rasterize — fill the ink box's ALPHA (a8, 0..255, row stride
 *               `stride`, rows of w bytes each) for one glyph at
 *               its subpixel phase (x26_6/y26_6, the low 6 bits of
 *               the placement). Returns 0 filled; nonzero = the
 *               glyph draws no ink (its advance still moves the
 *               pen). The compositing is the kernel's: each pixel
 *               blends fg with what is under it, deterministically:
 *               c = (fg * a + old * (255 - a)) / 255, integer floor.
 * An ink box wider or taller than WORLD_ENGINE_INK_MAX pixels
 * draws no ink at all (the channel's carry cap — the same refusal
 * discipline as a color it cannot parse). */
typedef struct world_text_engine {
    void *ctx;
    world_font (*font_for)(void *ctx, const char *utf8, size_t len);
    int (*shape)(void *ctx, world_font f, int size_26_6,
                 const char *utf8, size_t len,
                 world_glyph *out, size_t max, size_t *n,
                 size_t *consumed);
    int (*metrics)(void *ctx, world_font f, int size_26_6,
                   world_font_metrics *m);
    int (*rasterize)(void *ctx, world_font f, void *glyph, int size_26_6,
                     int x26_6, int y26_6,
                     unsigned char *a8, int w, int h, int stride);
} world_text_engine;

#define WORLD_ENGINE_GLYPHS_MAX 512  /* glyphs per shape call */
#define WORLD_ENGINE_INK_MAX    256  /* the ink box carry cap, px */

/* Attach an engine to a caller-owned raster (ADR-0127). The
 * engine pointer is stored, never copied; the ctx's life is the
 * consumer's. Returns 0 attached, -1 refused (the raster's scale
 * yields a size the contract cannot carry, or the scratch
 * allocation failed — either way the raster keeps rendering the
 * built-in face and world_raster_engine answers NULL).
 * set_engine(NULL) detaches and frees the derived scratch — the
 * glyph cache is a derived artifact, not a store: detach and the
 * raster renders the built-in face's pixels again, no residue. */
int world_raster_set_engine(world_raster *r,
                            const world_text_engine *e);

/* The attached engine (NULL = the built-in face — the query the
 * refused-attach contract answers with). */
const world_text_engine *world_raster_engine(const world_raster *r);

/* Write a deterministic 24-bit BMP (BITMAPINFOHEADER, bottom-up
 * rows padded to 4 bytes, no timestamps): the same raster always
 * writes the same bytes. Returns 0 on success, -1 on argument or
 * I/O errors. The 54-byte header is a pure function of the pixel
 * array — nothing else enters the file. */
int world_raster_write_bmp(const world_raster *r, const char *path);

/* ---- Law 5: text positions (the grapheme half) -------------------- */

/* The kernel's canonical text unit is the extended grapheme cluster
 * (UAX #29, ADR-0126): the caret, the selection, an input method's
 * composing region all move by CLUSTER, not by codepoint — a
 * position that splits a cluster is invalid by law. The address is
 * the UTF-8 BYTE OFFSET; every function is pure (no world, no
 * allocation — it reads the bytes and answers):
 *
 *   world_text_cluster_next(s, len, pos) — the next cluster
 *       boundary STRICTLY AFTER pos (len itself if none; pos is
 *       not required to be a boundary — the walk degrades forward,
 *       byte by byte for invalid bytes: one byte, one cluster,
 *       never a stall);
 *   world_text_cluster_prev(s, len, pos) — the last boundary
 *       STRICTLY BEFORE pos (0 if none; pos > len is clamped);
 *   world_text_is_boundary(s, len, pos) — the boundary decision at
 *       pos (0 and len are boundaries — GB1/GB2; a position that
 *       splits a CODEPOINT is never one; pos > len or s == NULL
 *       answer false).
 *
 * The property data is GENERATED from the Unicode UCD (Unicode
 * 16.0.0 at landing; the sources committed at tests/fixtures/ for
 * provenance, the table regenerated by scripts/
 * gen_textpos_table.py) and stamped by
 * world_text_unicode_version — a Unicode refresh is a deliberate,
 * visible commit, not a silent drift. The glyph SHAPING half is
 * the injected engine's (the next leg); this half is the
 * positions, and they are the kernel's because every channel —
 * pixels, semantics, the composition — must agree on where the
 * boundaries are. */
size_t world_text_cluster_next(const char *utf8, size_t len, size_t pos);
size_t world_text_cluster_prev(const char *utf8, size_t len, size_t pos);
bool   world_text_is_boundary(const char *utf8, size_t len, size_t pos);

/* The Unicode version of the embedded grapheme-break data ("16.0.0"
 * at landing) — the kernel's claim about its own table; the battery
 * pins it against the fixture's own header so a refresh cannot
 * land silently. */
const char *world_text_unicode_version(void);

/* ---- Law 6: the act path ----------------------------------------- */

/* A transition: on `event`, from state `from`, append an entry of
 * kind `entry_kind` and move to state `to`. Tables are static const
 * arrays; the interactor copies the strings it needs. */
typedef struct {
    const char *event;
    const char *from;
    const char *entry_kind;
    const char *to;
} world_transition;

world_interactor *world_interactor_new(world *a, const char *name,
                                     const char *initial_state,
                                     const world_transition *table,
                                     int n);
/* Mount / unmount a machine on a presentation object (by path).
 * Many-to-many; both idempotent. A mount is the declared affordance:
 * "this object offers this machine's behaviors". */
void world_mount(world *a, world_interactor *m, const char *node_path);
void world_unmount(world *a, world_interactor *m, const char *node_path);

/* Dispatch an event. The machine's current state is a FOLD of its
 * transition entries in the visible prefix (undo-correct by
 * construction). Transition-only:
 *   - no mount for (m, node_path)        → 0, no entry, no work;
 *   - no transition from state on event  → 0, no entry, no work;
 *   - transition found → exactly one entry {machine,on,from,to}.
 * Returns the entry's seq. */
world_seq world_dispatch(world *a, world_interactor *m, const char *event,
                       const char *node_path);

/* Compile a hit into a typed command: one "act.command" entry
 * {"on":path,"command":...,"x":...,"y":...}. A click is a command to
 * a typed object, never a bare coordinate (Genera's law). */
world_seq world_command(world *a, const char *node_path,
                      const char *command, double x, double y);

/* ---- Law 7: the commitment protocol ------------------------------ */

/* Open a machine-side promise: one "protocol.open" entry
 * {"name":...,"kind":expects}. The handle stays queryable for the
 * session's life (history is never rewritten; the cursor decides
 * what is visible). */
world_protocol *world_protocol_open(world *a, const char *name,
                                  const char *expects);
/* Complete the promise: one "protocol.complete" entry whose just =
 * (the open entry's seq) — the closure pointer. Returns 0 (no entry)
 * if the promise is not visibly open. */
world_seq world_protocol_complete(world_protocol *p, const char *payload_json);
/* Cancel the promise: one "protocol.cancel" entry, same closure
 * pointer discipline. */
world_seq world_protocol_cancel(world_protocol *p, const char *reason);
/* Is the promise open in the VISIBLE present? (A fold: undo before
 * the completion re-opens it.) A promise whose lifecycle is inside
 * the epoch answers closed — the guard folds lifecycles whole, so
 * the fold is itself the proof (ADR-0104). */
bool world_protocol_is_open(const world_protocol *p);

/* Adopt a promise that is already history (ADR-0105): wrap the
 * protocol.open entry at `open_seq` in a live handle — the
 * restored session's continuation path (restore rebuilds the FOLD;
 * adopt re-attaches the CONVERSATION). The entry must be a VISIBLE
 * protocol.open act whose payload carries a "name" (the kernel's
 * writers always write it): a folded promise refuses for free (the
 * epoch answers as itself, kind world.epoch — a folded lifecycle
 * is atomic, there is no conversation left to attach), and so do
 * invisible seqs and non-protocol.open kinds. The handle answers
 * through the same folds world_protocol_open's handles do (is_open,
 * complete, cancel, the compaction guard); adopting the same entry
 * twice yields two handles with the same answers — the fold is the
 * state, the handle is a lens. */
world_protocol *world_protocol_adopt(world *a, world_seq open_seq);

/* ---- The world session (ADR-0114): K1 objects, K2 turns, K3
 * settlement, K4 vocabulary --------------------------------------
 *
 * The third-edition face mounted on the ledger: the UI is a WORLD,
 * not a conversation about one — the shown object IS the acted-on
 * object. Four mechanisms, four laws:
 *
 *   K1 THE WORLD LEDGER   objects with kernel-minted identity;
 *                         the world is a fold of world.* entries
 *                         (undo-correct by construction, the same
 *                         law 2 that owns every other fold).
 *   K2 THE TURN           an act is an optimistic transaction:
 *                         open at a base, buffer acts, validate the
 *                         read-set against the base at commit —
 *                         a stale world refuses, loudly.
 *   K3 THE SETTLEMENT     derived values recompute by tracked
 *                         dependency, AT MOST ONCE per settle, an
 *                         unchanged value does not propagate, and
 *                         present happens AFTER settle (frame_end
 *                         settles first).
 *   K4 THE VOCABULARY     verbs belong to types; what an object
 *                         affords NOW is a function of its state —
 *                         one source (the fold), never a second
 *                         store, and the gate enforces it on every
 *                         world act.
 *
 * v0.19.0 (ADR-0114): the face lands with its battery group
 * K1.x/K2.x/K3.x/K4.x and the mutation baseline M16/M17. */

/* ---- K1: the world of objects ------------------------------------ */

/* Create a typed object through the single gate — exactly one
 * "world.create" entry {"id":N,"type":...,"fields":...}. The id is
 * minted by the kernel (monotonic per session; undo and abort do
 * NOT rewind the counter — identity is never reused). Refused
 * (0, no entry) when the type is not in the vocabulary. */
world_obj_id world_create(world *a, const char *type,
                              const char *fields_json,
                              world_actor who);

/* Act on an object through the single gate — one "world.act" entry
 * {"id":N,"verb":...,"fields":...} replacing the object's fields.
 * Refused (0, no entry) when the object is absent in the visible
 * present, or the verb is not currently afforded (K4's law). */
world_seq world_act(world *a, world_obj_id id, const char *verb,
                        const char *fields_json,
                        world_actor who);

/* Erase an object — one "world.erase" entry {"id":N}; the built-in
 * verb, afforded iff the object is present. */
world_seq world_erase(world *a, world_obj_id id,
                          world_actor who);

/* The world is a FOLD over the visible prefix: these read the
 * present (undo-correct, compaction-correct — the epoch carries
 * the world snapshot in memory). */
bool        world_has(const world *a, world_obj_id id);
const char *world_type(world *a, world_obj_id id);   /* NULL if absent;
                                             kernel-owned scratch, valid
                                             until the next world query */
const char *world_fields(world *a, world_obj_id id); /* the same scratch
                                             discipline as world_dump */
world_seq    world_stamp(const world *a, world_obj_id id);  /* last world entry
                                                  touching it; 0 if absent */
size_t      world_each(const world *a, world_obj_id *out,
                            size_t max);   /* ids present now, ascending;
                                             count returned (may exceed max) */

/* ---- K2: the turn -------------------------------------------------- */

typedef struct world_turn world_turn;

typedef enum {
    WORLD_TURN_OPEN = 0,     /* buffering acts; nothing is history yet */
    WORLD_TURN_CONFIRM,      /* base validation refused; the actor decides */
    WORLD_TURN_COMMITTED,
    WORLD_TURN_ABORTED
} world_turn_status_val;      /* (name avoids the clash with the
                              * world_turn_status() query below) */

/* Open the ONE turn a session may hold (NULL if one is already
 * open — a user has one act in flight at a time). The base is the
 * visible present's seq (world_now) at open. */
world_turn *world_turn_open(world *a, world_actor who);
world_turn_status_val world_turn_status(const world_turn *t);

/* Read an object in the turn's PROVISIONAL world (the visible
 * present + the turn's buffered acts). Reading enters the
 * read-set: commit must prove the object present and unchanged
 * since the base. */
const char *world_turn_read(world_turn *t, world_obj_id id);

/* Buffer acts — NO entry exists until commit (the ledger is
 * untouched; the dump does not move). Availability is checked
 * against the PROVISIONAL state at buffer time (K4). Returns the
 * minted id (creates), 1 (acts/erases), or 0 on refusal. */
world_obj_id world_turn_create(world_turn *t, const char *type,
                              const char *fields_json);
int         world_turn_act(world_turn *t, world_obj_id id,
                           const char *verb, const char *fields_json);
int         world_turn_erase(world_turn *t, world_obj_id id);

/* The provisional fields of one object (NULL if absent). */
const char *world_turn_get(world_turn *t, world_obj_id id);

/* K2, the staged write (ADR-0124) — composition as a turn. A
 * provisional replacement of ONE object's fields: an input method's
 * preedit, staged keystroke by keystroke, visible through the turn's
 * PROVISIONAL world (world_turn_get / the projection) while the
 * ledger stands still. The contract:
 *   - re-staging the same object REPLACES the earlier stage — a
 *     composition is ONE provisional state updated wholesale, never
 *     a history of keystrokes;
 *   - at commit the staged object lands as exactly ONE world.act
 *     (one undo step — the preedit never touches the undo stack);
 *   - the mixed forms refuse: a staged write and a buffered act (or
 *     erase) on the same object cannot share a turn (the order was
 *     never chosen);
 *   - availability is checked against the PROVISIONAL state at
 *     stage time (K4, the same rule the buffered acts follow);
 *   - the staged write is read like the others: the object joins the
 *     read-set, and the abort is byte-identical (the turn never
 *     happened, the minted ids never handed out).
 * The consumer's composition discipline (the field convention the
 * types carry — text, selection, the composing region; the caret
 * rules; when to finish on focus loss) lives ABOVE this: the kernel
 * provides the two ends, commit and abort, and refuses to know the
 * input method exists. */
int world_turn_stage(world_turn *t, world_obj_id id, const char *verb,
                     const char *fields_json);

/* Commit: validate the read-set against the base (every read
 * object present and last-touched at or before the base world),
 * then append the buffered acts through the single gate in order.
 * Returns 1 ok, 0 validation refused (the turn moves to CONFIRM,
 * nothing applied, conflicts queryable), -1 bad state (closed or
 * empty turn, NULL) or an allocation failure mid-flush (nothing
 * applied — the acts that had landed roll back — and the turn stays
 * OPEN for a retry or an abort; ADR-0122). The turn is an optimistic
 * transaction —
 * Harris, Marlow, Peyton Jones & Herlihy, PPoPP'05. */
int world_turn_commit(world_turn *t);

/* The actor's visible override: commit despite the conflicts. */
int world_turn_force(world_turn *t);

/* The conflicts: read-set members whose visible state differs
 * from the base world. Written to out (up to max); count
 * returned. */
size_t world_turn_conflicts(const world_turn *t, world_obj_id *out,
                            size_t max);

/* Abort: the turn never happened — nothing was committed, and the
 * minted ids are never handed out again. */
void world_turn_abort(world_turn *t);

/* ---- K3: derived settlement --------------------------------------- */

/* The tracked reader: settlement's measurement instrument. Every
 * read is recorded as a dependency (object -> its stamp, the
 * membership version, derive -> its value stamp), so the next
 * settle recomputes exactly what a change dirties. Values read
 * through one reader are borrowed until its next call. */
typedef struct world_read world_read;

const char *world_read_fields(world_read *r, world_obj_id id);
bool        world_read_has(world_read *r, world_obj_id id);
world_seq    world_read_stamp(world_read *r, world_obj_id id);
size_t      world_read_each(world_read *r, world_obj_id *out,
                           size_t max);   /* the world's ids — the
                                             membership dependency */
double      world_read_derive(world_read *r, const char *name);

typedef double (*world_derive_fn)(void *ctx, world_read *r);

/* Register a derived value. fn must be a pure function of what it
 * reads through r (it must not touch the kernel: no commits, no
 * turns — reading is all settlement gives it). */
world_derive *world_derive_new(world *a, const char *name,
                              world_derive_fn fn, void *ctx);

/* Settle every dirty derive against the PRESENTED world (the
 * visible present + the open turn's buffered acts), each AT MOST
 * ONCE per settle, dependencies first. A dependency cycle refuses:
 * the cycling derives are flagged in error and read NaN until
 * their inputs change. Returns the count evaluated. */
size_t world_settle(world *a);

double world_derive_value(const world *a, const char *name); /* NaN when
                                                  unknown or in error */
bool   world_derive_dirty(const world *a, const char *name);
bool   world_derive_error(const world *a, const char *name);

/* world_frame_end settles FIRST: present after settle is the law
 * (the frame the human sees carries settled values). */

/* ---- K4: the verb vocabulary -------------------------------------- */

typedef struct {
    const char *verb;         /* NULL terminates the table */
    /* availability over the object's CURRENT fields; NULL = the
     * declaration is the affordance (always available). */
    bool (*afforded)(void *ctx, world_obj_id id,
                     const char *fields_json);
} world_verb;

typedef struct {
    const char *type;
    const world_verb *verbs;  /* static const table; must outlive
                              * the session (the kernel borrows it) */
    /* K5 (ADR-0117): how the type SHOWS. Called at frame_end,
     * after settle, with the object's fields at the PRESENTED
     * revision (the visible present + the open turn's buffered
     * acts); fills the node via world_node_text/value/rect/flag.
     * Must be pure over its arguments (no commits, no turns —
     * presenting reads, it does not act). NULL = the type declares
     * no kernel-driven form (the app owns the node's content). */
    void (*present)(void *ctx, world_obj_id id, const char *type,
                    const char *fields_json, world_node *into);
    void *ctx;                /* passed to every afforded() and
                              * present() */
} world_type_def;

void world_vocab_define(world *a, const world_type_def *def);

/* The affordance list of an object NOW (the fold is the single
 * source: no second store anywhere). Verbs borrowed from the
 * caller's table; count returned (may exceed max). */
size_t world_affordances(const world *a, world_obj_id id,
                         const char **out, size_t max);
/* The same list against the turn's PROVISIONAL world (what the
 * turn may do next). */
size_t world_turn_affordances(const world_turn *t, world_obj_id id,
                              const char **out, size_t max);

/* ---- K5: the projection (ADR-0117) -------------------------------- */

/* Bind a frame node to an object: the node's identity becomes the
 * object's id ("object" role, the id as the name — path-stable,
 * law 5). At frame_end — after settle, before any walk — the
 * object's type def's present fn fills the node from the fields
 * at the PRESENTED revision, so a turn's buffered move is VISIBLE
 * in the frame before commit (the direct-manipulation thesis,
 * W3). An object absent at the revision (erased, undone, or the
 * buffered create that aborted) leaves the node OUT of the frame
 * entirely: the projection shows the world, nothing else. The
 * binding may be declared before the object exists (a turn's
 * buffered create shows the moment the create is buffered). */
world_node *world_node_object(world_node *parent, world_obj_id id);

/* The consistency audit (ADR-0118): count the violations in the
 * LAST committed frame — (a) provenance: the frame's entry left
 * the visible prefix (undo moved past it — the ledger withdrew
 * the picture's claim; 1 reported, the whole picture is
 * unclaimed); (b) ghosts: object nodes whose id does not resolve
 * in the PRESENTED world (erased, undone, or an aborted create).
 * 0 = the picture is the world. Nonzero means: re-frame before
 * presenting. The check is one-directional BY DESIGN (every
 * object IN the picture must be in the world; the world may have
 * moved on — that is what a new frame is for). */
size_t world_frame_audit(const world *a);


#ifdef __cplusplus
}
#endif
#endif /* PLANEX_WORLD_H */
