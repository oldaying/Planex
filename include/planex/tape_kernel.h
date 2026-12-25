/* tape_kernel.h — the public face of the tape stratum (ADR-0052 Decision 1)
 * v6_ prefix: coexists with the quarantine leg (conv/tape/c, tape_ prefix)
 * in the same differential binary with zero symbol collision. The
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
typedef enum { V6_ACTOR_HUMAN, V6_ACTOR_MACHINE, V6_ACTOR_MERGE } V6Actor;

#define V6_GAP_KIND "__gap__"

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
} V6Physics;
extern const V6Physics V6_PHYSICS;

/* ---- Entry: the framework's single bedrock object ---- */
typedef struct {
    Seq seq;
    const char *kind;        /* borrowed string (gap entries point at a static literal) */
    const char *payload;     /* compact JSON text */
    Seq *just;               /* justification pointer array (self-owned copy) */
    int njust;
    V6Actor actor;
    double wall_ms;         /* M1 (ADR-0095): DISPLAY-ONLY metadata — the
                             * physical clock records when the entry was
                             * minted for human-readable logs; it is NEVER
                             * causal order (the tick/Seq above is), never
                             * a fold input, and never a law's premise.
                             * Determinism = one time source, the tick. */
} V6Entry;

/* ---- check()'s two-valued result ---- */
typedef struct { bool ok; const char *reason; } V6Outcome;

/* ---- Session types (Honda 1993 lineage, educational full form: branch + recursion) ----
 * Protocol algebra  P ::= eps | !a.P | ?a.P | P+P (choice) | P&P (offer) | mu X.P | X
 * compiled to a linear stepper + two tables:
 *   <choice> sentinel steps + choice_at[i] -> branch-start index array (branch points)
 *   <end>/<loop L> sentinel steps + loops[i] -> backjump targets (branch re-pick / tail-recursion cycle)
 * The kernel type is unchanged (linear steps array); the stepper upgrades
 * to branch-aware — the tape's gap-ification path is untouched (the one-sided promise law stands). */
typedef struct { char guard; const char *kind; } V6Step;
typedef struct {
    V6Step *steps; int nsteps; int i;
    /* extended state for branch/recursive compilation (0/NULL for linear protocols) */
    int  *choice_at;        /* [sentinel step idx] -> branch start (nested expansion) */
    int  nchoice;           /* number of <choice> sentinel steps (extended-state length) */
    int  *loops;            /* [sentinel step idx] -> backjump target */
    int  nloops;
    bool owned_kinds;        /* drag ctor owns its dup'd kind (true);
                             * the compile product borrows the AST's strings
                             * (false — the AST must outlive the protocol; the borrow is legal) */
} V6Protocol;

/* Protocol-algebra AST (C side: node tag + child fields) */
typedef enum {
    V6_P_NIL, V6_P_SEND, V6_P_RECV,
    V6_P_CHOOSE, V6_P_OFFER, V6_P_REC, V6_P_VAR
} V6ProtoTag;
typedef struct V6Proto V6Proto;
struct V6Proto {
    V6ProtoTag tag;
    const char *kind;        /* the SEND/RECV action kind */
    const char *var;         /* REC binding name / VAR reference name */
    V6Proto *cont;           /* SEND/RECV/REC continuation */
    V6Proto *left, *right;   /* CHOOSE/OFFER's two branches */
};

/* AST constructors (zero-dependency factories; freed by v6_proto_free) */
V6Proto *v6_p_nil(void);
V6Proto *v6_p_send(const char *kind, V6Proto *cont);
V6Proto *v6_p_recv(const char *kind, V6Proto *cont);
V6Proto *v6_p_choose(V6Proto *l, V6Proto *r);
V6Proto *v6_p_offer(V6Proto *l, V6Proto *r);
V6Proto *v6_p_rec(const char *var, V6Proto *body);
V6Proto *v6_p_var(const char *name);
void      v6_proto_free(V6Proto *p);

/* Duality: send<->recv, choice<->offer — the same dialogue from the responder's view */
V6Proto *v6_proto_dual(V6Proto *p);

/* Compile: AST -> branch-aware linear V6Protocol (sentinels + backjump table) */
V6Protocol *v6_proto_compile(const V6Proto *p);
void v6_protocol_free(V6Protocol *p);          /* original API retained */

V6Protocol *v6_protocol_drag(void);            /* linear drag (legacy example retained) */
V6Outcome v6_session_step(V6Protocol *p, bool human, const char *kind);
void v6_protocol_free(V6Protocol *p);

/* Branch-aware protocol stepping (the C face of tape_st.step_ext): <choice> branch pick
 * + sentinel backjumps (<loop> -> body start / <end> -> choice point) + nested-choice
 * descent; 64-hop cap (so a pathological protocol cannot hang the stepper). */
V6Outcome v6_session_step_ext(V6Protocol *p, bool human,
                              const char *kind);


/* ---- the Tape proper ---- */
typedef struct {
    const char *name;
    V6Entry *entries;
    size_t n, cap;
    Seq cursor;              /* "now" */
    double clock_ms;         /* projection clock */
    V6Protocol *proto;       /* may be NULL */
} V6Tape;

void v6_tape_init(V6Tape *t, const char *name, V6Protocol *proto);
void v6_tape_free(V6Tape *t);
Seq v6_tape_head(const V6Tape *t);
size_t v6_tape_len(const V6Tape *t);

/* Machine breach = internal error: longjmp out (the closest C shape to a Python exception) */
#include <setjmp.h>
extern jmp_buf v6_fail_jmp;
extern const char *v6_fail_msg;
void v6_tape_fail(const char *msg);

/* The single entry point into the band. A human entry without protocol
 * leave -> kind=__gap__; returns gap_reason (NULL = no gap). An illegal machine entry -> v6_tape_fail. */
const char *v6_tape_append(V6Tape *t, const char *kind,
                            const char *payload_json,
                            const Seq *just, int njust, V6Actor actor);

void v6_tape_seek(V6Tape *t, Seq seq);
Seq v6_tape_undo(V6Tape *t);
Seq v6_tape_redo(V6Tape *t);
size_t v6_tape_gaps(const V6Tape *t, Seq *out, size_t max_out);
size_t v6_tape_why(const V6Tape *t, Seq seq, Seq *chain, size_t max_n);

typedef void (*V6FoldFn)(void *acc, const V6Entry *e);
void v6_tape_fold(const V6Tape *t, V6FoldFn fn, void *acc,
                  Seq until, Seq since);

/* ---- Band-tail compaction (ADR-0051 falsification criterion 4's mechanism; C face of Python law 9) ----
 * Contract: runs only when cursor == head (compaction over a cursor left in
 * the past = spacetime tear, v6_tape_fail); the snapshot entry seq=1 is a
 * first-class citizen (payload supplied by the caller, the kernel guesses
 * no reducer), just=(cut,) records the folded segment's end; the retained
 * window renumbers seq 2..N with just re-aimed (justification pointing
 * into the folded segment re-aims at the snapshot=1; intra-window pointers
 * keep relative structure); head<=keep is idempotent, returns 0; atomicity:
 * any unsatisfied constraint fails with the band unchanged. Returns the
 * number of original entries folded.
 * Protocol alignment: the V6Tape protocol is a single active step (proto->i)
 * with no per-seq snapshot state — the Python parent's _protocol_at
 * alignment is held by the caller on the C side (the C kernel has no such
 * dict); the contract is registered here. */
long v6_tape_compact(V6Tape *t, long keep,
                     const char *snapshot_kind,
                     const char *snapshot_payload_json);

/* ---- Periodic-snapshot anchored queries (the C face of tape_periodic.py) ----
 * The nearest snapshot_kind entry at or before seq (binary locate + look
 * back, scanning inside the true window). Returns NULL = no anchor. */
const V6Entry *v6_tape_snapshot_before(const V6Tape *t, Seq seq,
                                        const char *snapshot_kind);

/* ---- LOD ladder + frame budget ---- */
typedef enum { V6_LOD_STALE = 0, V6_LOD_SKELETAL = 1, V6_LOD_REDUCED = 2,
               V6_LOD_FULL = 3 } V6Lod;
typedef enum { V6_STRICT, V6_PERMISSIVE } V6Policy;
typedef struct { double budget_ms; V6Policy policy; } V6FrameBudget;
typedef struct {
    Seq seq; double wall_ms, cost_ms; V6Lod lod;
    double budget_ms; bool on_time;
} V6Frame;

V6Lod v6_budget_decide(const V6FrameBudget *b, double cost_ms);
bool v6_frame_honored(const V6Frame *f);
V6Frame v6_physical_contract(const V6Tape *t, double cost_ms,
                              const V6FrameBudget *b);

/* ---- the attention ledger ---- */
typedef struct { Seq seq; const char *label; double cost_chunks; bool legal; }
    V6AttentionEvent;
typedef struct { V6AttentionEvent *log; size_t n, cap; double budget_chunks; }
    V6AttentionLedger;

void v6_ledger_init(V6AttentionLedger *l, double budget_chunks);
V6AttentionEvent *v6_ledger_bill(V6AttentionLedger *l, Seq seq,
                                 const char *label, double cost_chunks,
                                 bool at_boundary);
size_t v6_ledger_overdrafts(const V6AttentionLedger *l,
                            const V6AttentionEvent **out, size_t max_out);
double v6_ledger_outstanding(const V6AttentionLedger *l);
void v6_ledger_free(V6AttentionLedger *l);

/* ---- arrangement (the dwelling contract) ---- */
typedef struct { char name[32]; double x, y; bool set; } V6PosRow;
typedef struct { V6PosRow rows[16]; size_t n; } V6PosTable;
typedef struct { const char *a, *b; } V6PosPair;

void v6_fold_positions(const V6Tape *t, V6PosTable *out);
bool v6_arrangement_invariant(const V6Tape *t, const V6PosTable *manual,
                               V6PosPair *overlaps, size_t max_ov,
                               size_t *n_ov);

#ifdef __cplusplus
}
#endif
#endif /* V6_TAPE_KERNEL_H */
