/* tape_kernel.h — the public face of the tape stratum (ADR-0052 Decision 1)
 * px_tape_ prefix: the planex tape-kernel face namespace (ADR-0096). Born as
 * v6_ — a temporary collision-avoidance prefix against the quarantined
 * conv/tape/c leg — it outlived its reason when ADR-0058 retired that leg,
 * and renamed to name the thing, not its birth generation. The
 * shipping kernel (px_) is the differential reference arm: linked only,
 * never modified.
 */
#ifndef PLANEX_TAPE_KERNEL_H
#define PLANEX_TAPE_KERNEL_H

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef long Seq;                 /* M1 (ADR-0095): the logical instant —
                                  * the single causal order of everything
                                  * (entries, samples, propagation, frames).
                                  * Strictly monotone, never reused. The
                                  * synchronous-languages lesson (Lustre/
                                  * Esterel, opened sources): order
                                  * suffices; a second time source
                                  * corrupts. wall_ms below is display
                                  * metadata, never causal order. */
typedef enum { PX_TAPE_ACTOR_HUMAN, PX_TAPE_ACTOR_MACHINE, PX_TAPE_ACTOR_MERGE } PXTapeActor;

#define PX_TAPE_GAP_KIND "__gap__"

/* Physical constants — the M8 human-constants contract (ADR-0095): every
 * value anchored to a source the 2026-12-25 excavation opened. cycle_ms=70
 * (cognitive processor cycle), direct_ms=100 (perceptual), attention_ms
 * (WM decay ≈7s): Card, Moran & Newell 1983 (MHP). working_memory_chunks=4
 * is Cowan's correction (BBS 24(1):97-185, 2001) over Miller's 7±2
 * (Psychological Review 63(2), 1956) — the modern value, deliberately
 * conservative. human_bits_per_sec=10: Zheng & Meister, Neuron
 * 113(2):192-204, 2025. The coupling's physical asymmetry, priced in
 * one place: frame budgets, LOD thresholds, attention accounting all
 * derive from here, not from scattered magic numbers. (E1–E3 heritage
 * note: MHP 1983 / Nielsen 1993 / Zheng & Meister 2025.) */
typedef struct {
    int cycle_ms; double direct_ms, flow_ms, attention_ms;
    int human_bits_per_sec, working_memory_chunks;
} PXTapePhysics;
extern const PXTapePhysics PX_TAPE_PHYSICS;

/* ---- Entry: the framework's single bedrock object ---- */
typedef struct {
    Seq seq;
    const char *kind;        /* borrowed string (gap entries point at a static literal) */
    const char *payload;     /* compact JSON text */
    Seq *just;               /* justification pointer array (self-owned copy) */
    int njust;
    PXTapeActor actor;
    double wall_ms;         /* M1 (ADR-0095): DISPLAY-ONLY metadata — the
                             * physical clock records when the entry was
                             * minted for human-readable logs; it is NEVER
                             * causal order (the tick/Seq above is), never
                             * a fold input, and never a law's premise.
                             * Determinism = one time source, the tick. */
} PXTapeEntry;

/* ---- check()'s two-valued result ---- */
typedef struct { bool ok; const char *reason; } PXTapeOutcome;

/* ---- Session types (Honda 1993 lineage, educational full form: branch + recursion) ----
 * Protocol algebra  P ::= eps | !a.P | ?a.P | P+P (choice) | P&P (offer) | mu X.P | X
 * compiled to a linear stepper + two tables:
 *   <choice> sentinel steps + choice_at[i] -> branch-start index array (branch points)
 *   <end>/<loop L> sentinel steps + loops[i] -> backjump targets (branch re-pick / tail-recursion cycle)
 * The kernel type is unchanged (linear steps array); the stepper upgrades
 * to branch-aware — the tape's gap-ification path is untouched (the one-sided promise law stands). */
typedef struct { char guard; const char *kind; } PXTapeStep;
typedef struct {
    PXTapeStep *steps; int nsteps; int i;
    /* extended state for branch/recursive compilation (0/NULL for linear protocols) */
    int  *choice_at;        /* [sentinel step idx] -> branch start (nested expansion) */
    int  nchoice;           /* number of <choice> sentinel steps (extended-state length) */
    int  *loops;            /* [sentinel step idx] -> backjump target */
    int  nloops;
    bool owned_kinds;        /* drag ctor owns its dup'd kind (true);
                             * the compile product borrows the AST's strings
                             * (false — the AST must outlive the protocol; the borrow is legal) */
} PXTapeProtocol;

/* Protocol-algebra AST (C side: node tag + child fields) */
typedef enum {
    PX_TAPE_P_NIL, PX_TAPE_P_SEND, PX_TAPE_P_RECV,
    PX_TAPE_P_CHOOSE, PX_TAPE_P_OFFER, PX_TAPE_P_REC, PX_TAPE_P_VAR
} PXTapeProtoTag;
typedef struct PXTapeProto PXTapeProto;
struct PXTapeProto {
    PXTapeProtoTag tag;
    const char *kind;        /* the SEND/RECV action kind */
    const char *var;         /* REC binding name / VAR reference name */
    PXTapeProto *cont;           /* SEND/RECV/REC continuation */
    PXTapeProto *left, *right;   /* CHOOSE/OFFER's two branches */
};

/* AST constructors (zero-dependency factories; freed by px_tape_proto_free) */
PXTapeProto *px_tape_proto_nil(void);
PXTapeProto *px_tape_proto_send(const char *kind, PXTapeProto *cont);
PXTapeProto *px_tape_proto_recv(const char *kind, PXTapeProto *cont);
PXTapeProto *px_tape_proto_choose(PXTapeProto *l, PXTapeProto *r);
PXTapeProto *px_tape_proto_offer(PXTapeProto *l, PXTapeProto *r);
PXTapeProto *px_tape_proto_rec(const char *var, PXTapeProto *body);
PXTapeProto *px_tape_proto_var(const char *name);
void      px_tape_proto_free(PXTapeProto *p);

/* Duality: send<->recv, choice<->offer — the same dialogue from the responder's view */
PXTapeProto *px_tape_proto_dual(PXTapeProto *p);

/* Compile: AST -> branch-aware linear PXTapeProtocol (sentinels + backjump table) */
PXTapeProtocol *px_tape_proto_compile(const PXTapeProto *p);
void px_tape_protocol_free(PXTapeProtocol *p);          /* original API retained */

PXTapeProtocol *px_tape_protocol_drag(void);            /* linear drag (legacy example retained) */
PXTapeOutcome px_tape_session_step(PXTapeProtocol *p, bool human, const char *kind);
void px_tape_protocol_free(PXTapeProtocol *p);

/* Branch-aware protocol stepping (the C face of tape_st.step_ext): <choice> branch pick
 * + sentinel backjumps (<loop> -> body start / <end> -> choice point) + nested-choice
 * descent; 64-hop cap (so a pathological protocol cannot hang the stepper). */
PXTapeOutcome px_tape_session_step_ext(PXTapeProtocol *p, bool human,
                              const char *kind);


/* ---- the Tape proper ---- */
typedef struct {
    const char *name;
    PXTapeEntry *entries;
    size_t n, cap;
    Seq cursor;              /* "now" */
    double clock_ms;         /* projection clock */
    PXTapeProtocol *proto;       /* may be NULL */
} PXTape;

void px_tape_init(PXTape *t, const char *name, PXTapeProtocol *proto);
void px_tape_free(PXTape *t);
Seq px_tape_head(const PXTape *t);
size_t px_tape_len(const PXTape *t);

/* Machine breach = internal error: longjmp out (the closest C shape to a Python exception) */
#include <setjmp.h>
extern jmp_buf px_tape_fail_jmp;
extern const char *px_tape_fail_msg;
void px_tape_fail(const char *msg);

/* The single entry point into the band. A human entry without protocol
 * leave -> kind=__gap__; returns gap_reason (NULL = no gap). An illegal machine entry -> px_tape_fail. */
const char *px_tape_append(PXTape *t, const char *kind,
                            const char *payload_json,
                            const Seq *just, int njust, PXTapeActor actor);

void px_tape_seek(PXTape *t, Seq seq);
Seq px_tape_undo(PXTape *t);
Seq px_tape_redo(PXTape *t);
size_t px_tape_gaps(const PXTape *t, Seq *out, size_t max_out);
size_t px_tape_why(const PXTape *t, Seq seq, Seq *chain, size_t max_n);

typedef void (*PXTapeFoldFn)(void *acc, const PXTapeEntry *e);
void px_tape_fold(const PXTape *t, PXTapeFoldFn fn, void *acc,
                  Seq until, Seq since);

/* ---- Band-tail compaction (ADR-0051 falsification criterion 4's mechanism; C face of Python law 9) ----
 * Contract: runs only when cursor == head (compaction over a cursor left in
 * the past = spacetime tear, px_tape_fail); the snapshot entry seq=1 is a
 * first-class citizen (payload supplied by the caller, the kernel guesses
 * no reducer), just=(cut,) records the folded segment's end; the retained
 * window renumbers seq 2..N with just re-aimed (justification pointing
 * into the folded segment re-aims at the snapshot=1; intra-window pointers
 * keep relative structure); head<=keep is idempotent, returns 0; atomicity:
 * any unsatisfied constraint fails with the band unchanged. Returns the
 * number of original entries folded.
 * Protocol alignment: the PXTape protocol is a single active step (proto->i)
 * with no per-seq snapshot state — the Python parent's _protocol_at
 * alignment is held by the caller on the C side (the C kernel has no such
 * dict); the contract is registered here. */
long px_tape_compact(PXTape *t, long keep,
                     const char *snapshot_kind,
                     const char *snapshot_payload_json);

/* ---- Periodic-snapshot anchored queries (the C face of tape_periodic.py) ----
 * The nearest snapshot_kind entry at or before seq (binary locate + look
 * back, scanning inside the true window). Returns NULL = no anchor. */
const PXTapeEntry *px_tape_snapshot_before(const PXTape *t, Seq seq,
                                        const char *snapshot_kind);

/* ---- LOD ladder + frame budget ---- */
typedef enum { PX_TAPE_LOD_STALE = 0, PX_TAPE_LOD_SKELETAL = 1, PX_TAPE_LOD_REDUCED = 2,
               PX_TAPE_LOD_FULL = 3 } PXTapeLod;
typedef enum { PX_TAPE_STRICT, PX_TAPE_PERMISSIVE } PXTapePolicy;
typedef struct { double budget_ms; PXTapePolicy policy; } PXTapeFrameBudget;
typedef struct {
    Seq seq; double wall_ms, cost_ms; PXTapeLod lod;
    double budget_ms; bool on_time;
} PXTapeFrame;

PXTapeLod px_tape_budget_decide(const PXTapeFrameBudget *b, double cost_ms);
bool px_tape_frame_honored(const PXTapeFrame *f);
PXTapeFrame px_tape_physical_contract(const PXTape *t, double cost_ms,
                              const PXTapeFrameBudget *b);

/* ---- the attention ledger ---- */
typedef struct { Seq seq; const char *label; double cost_chunks; bool legal; }
    PXTapeAttentionEvent;
typedef struct { PXTapeAttentionEvent *log; size_t n, cap; double budget_chunks; }
    PXTapeAttentionLedger;

void px_tape_ledger_init(PXTapeAttentionLedger *l, double budget_chunks);
PXTapeAttentionEvent *px_tape_ledger_bill(PXTapeAttentionLedger *l, Seq seq,
                                 const char *label, double cost_chunks,
                                 bool at_boundary);
size_t px_tape_ledger_overdrafts(const PXTapeAttentionLedger *l,
                            const PXTapeAttentionEvent **out, size_t max_out);
double px_tape_ledger_outstanding(const PXTapeAttentionLedger *l);
void px_tape_ledger_free(PXTapeAttentionLedger *l);

/* ---- arrangement (the dwelling contract) ---- */
typedef struct { char name[32]; double x, y; bool set; } PXTapePosRow;
typedef struct { PXTapePosRow rows[16]; size_t n; } PXTapePosTable;
typedef struct { const char *a, *b; } PXTapePosPair;

void px_tape_fold_positions(const PXTape *t, PXTapePosTable *out);
bool px_tape_arrangement_invariant(const PXTape *t, const PXTapePosTable *manual,
                               PXTapePosPair *overlaps, size_t max_ov,
                               size_t *n_ov);

#ifdef __cplusplus
}
#endif
#endif /* PX_TAPE_KERNEL_H */
