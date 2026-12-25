/*
 * planex.h - Planex aggregate header
 *
 * Planex = Plane + X
 *
 * An experiment: what if a UI library's core abstractions were
 * Relation + Estimate + Closure, not Component + State + Event?
 *
 * Two layers, one library (ADR-0056): this header is the public
 * seven-abstraction surface; the kernel underneath is the band
 * kernel (append-only entries + a cursor, tape_kernel.h) — every
 * px_* operation below appends to it. The surface is the language;
 * the band is the mechanism.
 *
 * Seven core abstractions (v0.7 — the founding three plus ADR-0008/0017/0018):
 *   - Relation: basic existence (UI is a network, not a tree)
 *   - Estimate: state with time + uncertainty
 *   - Closure:  5-stage execution unit (Goal→Intent→Action→
 *               Execution→Evaluation; ADR-0005 moved Norman's
 *               evaluation side into the Perception abstraction)
 *   - Perception: presentation, the machine → human direction
 *   - px_loop (Feedback): closed-loop control with a time budget
 *   - intent compilation (hit.c): pointer/key events → typed intent
 *   - px_interaction: continuous interaction process (trajectory,
 *               bridges, phase estimate)
 *
 * These come from:
 *   - Cognitive science (Norman 7-stage model, Friston predictive coding)
 *   - Mathematics (relation networks, constraint systems)
 *   - Alternative UI history (Sketchpad 1963, Garnet interactor,
 *     Genera presentation types)
 *
 * Status: v0.10.9 — stdout + windowed demos (X11/Win32/Cocoa) and a
 * headless backend, an AT-SPI2 a11y bridge behind its flag, and a
 * UBSan-strict CI battery. The current map is
 * docs/concepts/state/architecture.md.
 *
 * Quick start:
 *
 *   #include "planex/planex.h"
 *
 *   px_graph*     g     = px_graph_new();
 *   px_estimate*  count = px_estimate_new(0, 1.0);
 *
 *   px_closure* inc = px_closure_new(
 *       "increment counter", PX_INTENT_REQUEST,
 *       on_inc, eval_nonneg, &app);
 *
 *   px_declare(g, inc,    PX_REL_TRIGGERS,   count);
 *   px_declare(g, &app,   PX_REL_CONTAINS,   count);
 *
 *   px_closure_trigger(inc, NULL, 0);
 *
 *   px_closure_free(inc);
 *   px_graph_free(g);
 *   px_estimate_free(count);
 *
 * Compatibility: C17, zero external dependencies.
 */
#ifndef PLANEX_H
#define PLANEX_H

/* v0.10 (ADR-0065): the install-consumer contract — this header must
 * compile under plain -std=c17 with NO feature macros from the caller.
 * nanosleep (px_sleep_ms below) needs _POSIX_C_SOURCE >= 199309L; we
 * request it ourselves instead of requiring every consumer to define
 * it. (glibc: only define if not already stricter.) */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define PLANEX_REQUESTED_POSIX_C_SOURCE 1
#define _POSIX_C_SOURCE 199309L
#endif

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/* ============================================================
 * Deprecation marking (ADR-0093, the deprecation-cycle system).
 * A registry 'deprecated' entry gets a compile-time warning on
 * every call site — the window is visible in the build log, not
 * only in the registry file. The warning is NOT -Werror'd away:
 * in-tree callers that deliberately exercise a deprecated API
 * (tests, migration examples) wrap the call in
 * PX_DEPRECATED_CALL(...) which suppresses exactly one call's
 * warning (the pragma dance below) — out-of-tree consumers
 * always see the warning.
 * ============================================================ */
#if defined(_MSC_VER) && !defined(__clang__)
#define PX_DEPRECATED(msg) __declspec(deprecated(msg))
#elif defined(__GNUC__) || defined(__clang__)
#define PX_DEPRECATED(msg) __attribute__((deprecated(msg)))
#else
/* Unknown compiler: the marking degrades to nothing rather than
 * breaking the build — the registry row remains the source of
 * truth for the window (ADR-0093). */
#define PX_DEPRECATED(msg)
#endif

/* In-tree deliberate users (tests exercising the window, migration
 * examples, the antipattern corpus) define PX_ALLOW_DEPRECATED
 * BEFORE including this header — one declaration of intent per
 * file, instead of per-call pragma dances. Out-of-tree consumers
 * always see the warning; that is the window's whole point. */
#if defined(PX_ALLOW_DEPRECATED)
#if defined(__GNUC__) || defined(__clang__)
_Pragma("GCC diagnostic ignored \"-Wdeprecated-declarations\"")
#elif defined(_MSC_VER)
/* MSVC's deprecation diagnostic is C4996; __pragma composes inside
 * a macro expansion where #pragma cannot go (the /WX windows job
 * errors on any unsilenced C4996 — the 83e0190 lesson). */
__pragma(warning(disable : 4996))
#endif
#endif

/* ============================================================
 * Basic geometry type
 * ============================================================ */

typedef struct {
    float x, y, w, h;
} px_rect;

static inline px_rect px_rect_make(float x, float y, float w, float h) {
    px_rect r = { x, y, w, h };
    return r;
}

/* ============================================================
 * Cross-platform sleep (used by examples + tests)
 * ============================================================ */

#ifdef _WIN32
#include <windows.h>
static inline void px_sleep_ms(int ms) { Sleep(ms); }
#else
#include <time.h>
static inline void px_sleep_ms(int ms) {
    struct timespec ts = { ms / 1000, (long)(ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}
#endif

/* ============================================================
 * Version
 * ============================================================ */

#define PLANEX_VERSION_MAJOR 0
#define PLANEX_VERSION_MINOR 10
#define PLANEX_VERSION_PATCH 9
#define PLANEX_VERSION "0.10.9"

/* ============================================================
 * Relation — basic existence
 *
 * UI is a network of relations, not a tree of components.
 * Relations are first-class: queryable, constrainable,
 * subscribable. "Components" are stable configurations of
 * relations, not primitive atoms.
 * ============================================================ */

typedef struct px_relation px_relation;
typedef struct px_graph    px_graph;

typedef enum {
    PX_REL_BESIDE,        /* spatial:      a beside b             */
    PX_REL_DEPENDS_ON,    /* dependency:   a depends on b         */
    PX_REL_TRIGGERS,      /* causal:       a triggers b           */
    PX_REL_VARIES_WITH,   /* temporal:     a varies with b        */
    PX_REL_AFFORDS,       /* affordance:   a affords action b     */
    PX_REL_CONTAINS,      /* containment:  a contains b           */
    /* v3 prototype (essence derivation v3, see docs/concepts/   */
    /* essence-derivation-v3.md). These make the 3-place nature */
    /* of relational ontology first-class: every relation can    */
    /* be scoped to an actor (NULL = universal).                */
    PX_REL_WITHDRAWS_FOR, /* Zuhandenheit: a withdrawn from actor b  */
    PX_REL_PRESENTS_FOR,  /* breakdown:   a present to actor b      */
    PX_REL_INTERPRETS_AS, /* semiotics:   a is read by actor b as c */
    PX_REL_COUNT          /* sentinel                                */
} px_rel_kind;

px_graph*    px_graph_new(void);
void         px_graph_free(px_graph* g);

/* Declare a relation. Returns NULL on failure. */
px_relation* px_declare(px_graph* g, void* a, px_rel_kind kind, void* b);

/* Retire the first relation matching (a, kind, b). Returns true if
 * an edge was removed — the edge-lifecycle counterpart of
 * px_has_relation.
 *
 * EDGE LIFECYCLE CONTRACT: edges name their endpoints by pointer,
 * and nothing cascades. Freeing an endpoint (region, closure,
 * interaction, estimate) without retiring its edges leaves them
 * DANGLING — px_query/px_afford_at will hand callers a dead
 * pointer. The declaring code owns the edges: retire them before
 * freeing the endpoint. (The CI-found dangling-AFFORDS regression
 * in examples/hover_drag_interaction.c is the pinning example;
 * tests/test_v07.c section F locks the discipline.) */
bool         px_undeclare(px_graph* g, void* a, px_rel_kind kind, void* b);

/* Query: does this relation exist? */
bool         px_has_relation(px_graph* g, void* a, px_rel_kind kind, void* b);

/* Query: all nodes related to `node` via `kind`. */
typedef struct {
    void** items;
    int    count;
} px_node_list;

px_node_list px_query(px_graph* g, void* node, px_rel_kind kind);
void         px_node_list_free(px_node_list* list);

/* Get the count of relations of a specific kind in the graph. */
int          px_graph_count(const px_graph* g);

/* ============================================================
 * Estimate — state with time + uncertainty
 *
 * State is not a static value. It is an estimate:
 *   - Carries confidence (Bayesian flavor)
 *   - Can be a trajectory (Time → Value) for animations
 *   - Changes notify observers
 *
 * Inspired by:
 *   - Conal Elliott FRP (Behavior = Time → a)
 *   - Friston predictive coding (state as posterior)
 *   - Spreadsheet cells (auto-dependency tracking)
 * ============================================================ */

typedef struct px_estimate px_estimate;
typedef void (*px_estimate_observer)(px_estimate* e, void* user);

px_estimate* px_estimate_new(double value, double confidence);
void         px_estimate_free(px_estimate* e);

/* v0.5: queries are now pure (const-correct). Previously these
 * auto-sampled animations on every read, which was an L2 semantic
 * leak (apparent query with side effect). The new contract is:
 *
 *   1. px_estimate_set / px_estimate_animate mutate state.
 *   2. px_estimate_advance(e, t_ms) explicitly advances animation
 *      state to time t_ms, finalizing if elapsed >= duration and
 *      caching the interpolated value mid-animation.
 *   3. px_estimate_value / px_estimate_now / px_estimate_is_animating
 *      are pure queries — they read the cached state without
 *      mutating anything.
 *
 * Migration: callers who relied on the old auto-sampling behavior
 * should call px_estimate_advance(e, px_now_ms()) before reading.
 *
 * See docs/concepts/leak-budgets.md §2 for the leak that this retires. */
double       px_estimate_value(const px_estimate* e);
double       px_estimate_confidence(const px_estimate* e);

/* v0.5: explicitly advance an estimate's animation state to time
 * t_ms (typically px_now_ms()). If the animation has finished
 * (elapsed >= duration), finalizes: clears animating, sets value
 * to target, fires observers. If mid-animation, caches the
 * interpolated value at t_ms (does NOT fire observers — continuous
 * change is not a discrete event). If not animating, no-op.
 *
 * Safe to call repeatedly; cheap when not animating. The "advance
 * then read" pattern replaces the old auto-sampling queries. */
void         px_estimate_advance(px_estimate* e, double t_ms);

/* Set value (cancels any ongoing animation). Notifies observers. */
void         px_estimate_set(px_estimate* e, double value, double confidence);

/* Begin a trajectory from current value to `target` over `duration_ms`.
 * Use px_estimate_sample() to read intermediate values, or call
 * px_estimate_advance(e, px_now_ms()) to bring cached value up to
 * current time before reading px_estimate_value(). This is the
 * kernel of all animation in Planex. */
void         px_estimate_animate(px_estimate* e, double target, double duration_ms);

/* Sample value at time t_ms (relative to animation start).
 * Uses ease-out curve. Returns current cached value if not animating.
 * Pure function of (state, t) — no side effects.
 *
 * To get the current animated value at the current wall-clock time,
 * either:
 *   px_estimate_advance(e, px_now_ms());  // then read px_estimate_value
 * or directly:
 *   px_estimate_sample(e, px_now_ms() - start_time);  // if start_time known
 * The first form is preferred (start_time is internal). */
double       px_estimate_sample(const px_estimate* e, double t_ms);

/* Get current cached value (alias of px_estimate_value). Kept for
 * back-compat with code that reads the cached value. To get the
 * animated value at the current time, call px_estimate_advance
 * first. */
double       px_estimate_now(const px_estimate* e);

/* Get the current monotonic time in milliseconds.
 * Used as the time source for animations. */
double       px_now_ms(void);

/* Is this estimate currently animating? Pure query — does not
 * finalize. To finalize an in-progress animation, call
 * px_estimate_advance(e, px_now_ms()). */
bool         px_estimate_is_animating(const px_estimate* e);

/* Subscribe to value changes. Returns immediately; observer
 * is called on every px_estimate_set(). */
void         px_estimate_observe(px_estimate* e, px_estimate_observer fn, void* user);

/* Unsubscribe a (fn, user) pair previously registered with
 * px_estimate_observe: removes and frees the FIRST matching observer
 * node — the exact inverse of one observe call. Returns true if a
 * node was removed, false when the pair is not registered.
 *
 * This is the observer-lifecycle primitive the derived machinery
 * relies on: px_derived_remove_source unsubscribes when a source
 * leaves a derived, and px_estimate_free unsubscribes a dying
 * derived from its still-live sources. Without it, the subscription
 * outlived whichever of the two died first. */
bool         px_estimate_unobserve(px_estimate* e, px_estimate_observer fn, void* user);

/* ============================================================
 * M3 — behavior/event typing (ADR-0095, the mechanism redesign).
 * State splits into two types: BEHAVIOR — a function of tick
 * (animation paths, drag intermediates; sampled, ledger-free) —
 * and EVENT — a discrete committed entry. Behavior evaluation
 * writes no band entry; it is sampled into frames. Events always
 * append exactly one entry. The Estimate family is the behavior
 * container (plane 2, on plane-1 ticks).
 * ============================================================ */
typedef enum px_state_kind {
    PX_STATE_EVENT           = 0,  /* discrete committed entry */
    PX_STATE_BEHAVIOR_SAMPLE = 1   /* sampled, ledger-free     */
} px_state_kind;

typedef struct px_state_record {
    px_state_kind kind;            /* which face of state this is */
    long long     tick;            /* the M1 causal order         */
    double        value;
    double        confidence;
} px_state_record;

/* M3 behavior face: sample the estimate's current behavior value at
 * the caller's logical instant `tick` into *out (kind =
 * PX_STATE_BEHAVIOR_SAMPLE). Ledger-free by construction — sampling
 * writes no band entry; the record carries tick-only causality
 * (no wall clock). Returns 0, or -1 on null args. (Name: distinct
 * from the internal px_estimate_sample(e, t_ms) animation evaluator
 * above — the behavior face is a typed record, not a raw value. */
int px_estimate_sample_behavior(const px_estimate* e, long long tick,
                                px_state_record* out);

/* M3 event face: commit a discrete state event — delegates to
 * px_estimate_set (the value-setting move, which appends exactly
 * one band entry) and fills *out as a PX_STATE_EVENT record
 * carrying the entry's tick. Returns 0, or -1 on null args. */
int px_estimate_commit_event(px_estimate* e, double value,
                             double confidence, px_state_record* out);

/* v0.6: predictive-coding loop — confidence gains a framework-side
 * consumer (Friston: "state as posterior estimate").
 *
 *   px_estimate_predict(e, expected, tolerance);  // register prediction
 *   px_estimate_set(e, observed, conf);           // resolves it
 *   px_estimate_surprise(e);                       // |observed - expected|
 *
 * On the resolving set: confidence = conf * exp(-|observed - expected|
 * / tolerance). Observations that violate predictions reduce
 * confidence even when the caller asserts 1.0; accurate predictions
 * keep it. One-shot per predict(); tolerance <= 0 is treated as 1.0.
 * Retires the "confidence is decorative" finding (no framework logic
 * consumed it before v0.6). */
void         px_estimate_predict(px_estimate* e, double expected,
                                 double tolerance);

/* v0.6: absolute prediction error of the last prediction-resolved
 * px_estimate_set (0.0 when no prediction was pending). Pure query. */
double       px_estimate_surprise(const px_estimate* e);

/* ============================================================
 * v0.7 (Line 3) — Estimate schema: the describable value contract
 *
 * Rich-typed hosts give every value a type for free; a C framework
 * can pay for the same semantics explicitly. An opt-in schema beside
 * the value declares WHAT the double means (kind), what it is CALLED
 * (name), and HOW it denotates (print) / compares (equal). Not a
 * type system — a describable contract. Zero cost when unset (the
 * zero-dependency rule is non-negotiable): the schema pointer is
 * borrowed, app-owned, typically a static const.
 *
 * What the contract buys:
 *   - tests assert "this estimate is INT and equals 3" (kind + value),
 *     not byte equality through a pointer
 *   - the a11y query side names values through the schema
 *     (px_a11y_set_value_estimate) instead of hand-formatted strings
 *   - the semantic-primitive axiom gains a mechanism carrier beside
 *     its documentation (leak-budgets.md: the void* L1 entry's
 *     retirement path — the contract half closes; the pointer half
 *     stays as documented host cost)
 * ============================================================ */

typedef enum {
    PX_VAL_NONE = 0,   /* no schema declared (the default) */
    PX_VAL_INT,        /* value() is an integer quantity (count, index) */
    PX_VAL_DOUBLE,     /* value() is a real measurement */
    PX_VAL_PERCENT,    /* value() is a 0..100 percentage */
    PX_VAL_BOOL,       /* value() is 0/1 */
    PX_VAL_TEXT,       /* value() is app-managed; print() denotates */
} px_value_kind;

typedef struct {
    px_value_kind kind;
    const char*   name;   /* semantic name ("count", "brightness"); NULL ok */

    /* Optional: denotate the value to text. NULL = kind default
     * (INT "%ld", DOUBLE "%.2f", PERCENT "%.0f%%", BOOL "on"/"off",
     * TEXT "<text>"). */
    void (*print)(double value, char* out, size_t out_size);

    /* Optional: kind-aware equality. NULL = kind default (INT/BOOL/
     * PERCENT exact; DOUBLE within 1e-9). */
    bool (*equal)(double a, double b);
} px_estimate_schema;

/* Declare (or replace, or clear with NULL) this estimate's schema.
 * The schema is BORROWED: the app owns its storage and lifetime —
 * a static const is the intended form. Zero cost when never called. */
void                      px_estimate_set_schema(px_estimate* e,
                                                 const px_estimate_schema* s);

/* The declared schema, or NULL when none (pure query). */
const px_estimate_schema* px_estimate_schema_of(const px_estimate* e);

/* Denotate the estimate's value through its schema (or the kind
 * default; "<untyped value>" when no schema). Writes at most
 * out_size bytes including the terminator. The seam the a11y query
 * side and kind-aware tests read. */
void                      px_estimate_describe(const px_estimate* e,
                                               char* out, size_t out_size);

/* Kind-aware equality through the schema (or the kind default);
 * false when either estimate has no schema or the kinds differ. */
bool                      px_estimate_value_equal(const px_estimate* a,
                                                  const px_estimate* b);

/* Stable name for a kind ("INT", "DOUBLE", ...); "NONE" for 0. */
const char*               px_value_kind_name(px_value_kind k);

/* ============================================================
 * Derived Estimate — automatic dependency tracking
 *
 * A derived estimate's value is computed from other estimates
 * via a pure function. When any source estimate changes, the
 * derived value is recomputed automatically — no manual
 * `recompute_*()` calls needed.
 *
 * Spreadsheet model: derived cell = formula + source cells.
 *
 * Usage:
 *   double sum(const px_estimate** srcs, int n, void* user) {
 *       double s = 0;
 *       for (int i = 0; i < n; i++) s += px_estimate_value(srcs[i]);
 *       return s;
 *   }
 *   px_estimate* srcs[] = {a, b, c};
 *   px_estimate* total = px_derived_new(sum, NULL, srcs, 3);
 *
 * v0.5: cycle detection is now implemented via a per-estimate
 * "recomputing" flag in px_derived_recompute. Cycles no longer
 * cause stack overflow; values along a cycle may be stale.
 * ============================================================ */

typedef double (*px_derive_fn)(px_estimate* const* sources, int n, void* user);

/* Create a derived estimate. The initial value is computed
 * immediately by calling fn with current source values.
 * Sources array is copied internally (caller may free it).
 * Returns NULL on failure. */
px_estimate* px_derived_new(px_derive_fn fn, void* user,
                             px_estimate** sources, int n_sources);

/* Stage 19: Dynamic sources — add/remove at runtime.
 * Lets derived estimates track dynamic lists (e.g. todo items
 * that are added/removed at runtime). */
px_estimate* px_derived_new_dynamic(px_derive_fn fn, void* user);
int          px_derived_add_source(px_estimate* derived, px_estimate* source);
int          px_derived_remove_source(px_estimate* derived, px_estimate* source);
int          px_derived_source_count(const px_estimate* derived);

/* Manually recompute a derived estimate. Usually unnecessary —
 * derived values auto-update when sources change. Use this only
 * when sources are mutated in ways that bypass px_estimate_set()
 * (e.g. animation sampling, direct memory writes).
 *
 * v0.5: cycle detection is now implemented. If the dependency
 * graph contains a cycle (A derived from B, B derived from A),
 * recompute will not stack-overflow; the cycle is broken by a
 * per-estimate "recomputing" flag. Values along the cycle may
 * be stale (the cycle has no well-defined resolution), but the
 * program does not crash. See docs/concepts/leak-budgets.md §2
 * for the L2 leak this retires. */
void         px_derived_recompute(px_estimate* derived);

/* ============================================================
 * Closure — 5-stage execution unit (user → machine direction)
 *
 * Per ADR-0005: Closure was 7 stages (Norman's complete model).
 * Now Closure covers only the execution side (Norman stages 1-4 + 7):
 *   1. Goal          (what the user wants)
 *   2. Intent        (translated to specific intent — typed value)
 *   3. Action        (the actual operation)
 *   4. Execution     (runtime carries it out)
 *   5. Evaluation    (machine-side: did we achieve the goal?)
 *
 * The evaluation side (Norman stages 5-6: Perception, Interpretation)
 * moved to the new Perception abstraction (see below).
 *
 * Mainstream UI libraries model only stages 2-4 (intent→action→exec)
 * as onClick callbacks. Planex models all 5 execution-side stages,
 * plus the evaluation side via Perception.
 *
 * Intent is a *value*, not a callback — this enables undo/redo,
 * replay, AI-agent driving, and time travel.
 * ============================================================ */

typedef enum {
    PX_INTENT_ASSERT,    /* "state is X"          — declare state    */
    PX_INTENT_REQUEST,   /* "please do X"          — ask for action   */
    PX_INTENT_PROMISE,   /* "I will do X"          — async, has time  */
    PX_INTENT_DECLARE,   /* "X is now true"        — change world     */
    PX_INTENT_EXPRESS,   /* "I feel X"             — pure expression  */
    PX_INTENT_COUNT      /* sentinel                                    */
} px_intent_kind;

typedef struct {
    px_intent_kind kind;
    void*          payload;       /* owned by closure until next trigger */
    size_t         payload_size;
} px_intent;

typedef struct px_closure px_closure;
typedef void  (*px_action_fn) (px_intent intent, void* user);
typedef bool  (*px_eval_fn)   (void* user);

/* Create a closure. `goal` is a human-readable description.
 * `action` and `evaluation` may be NULL.
 *
 * Per ADR-0005: the `perception` parameter was REMOVED. Perception
 * is now a separate first-class abstraction — see px_perception_new()
 * below. Existing code that passed a perception callback should move
 * it to a separate px_perception_new() call. */
px_closure* px_closure_new(
    const char*      goal,
    px_intent_kind   intent_kind,
    px_action_fn     action,
    px_eval_fn       evaluation,
    void*            user);

void         px_closure_free(px_closure* c);

/* v0.7 Line 5 (ADR-0019): create a closure WITH its undo graph —
 * the constructor split that retires the last aggregate L2 leak.
 * The graph arrives with the closure, before any trigger can race
 * it; the ordering mistake (trigger before bind) is unwritable.
 * Passing NULL graph is the explicit no-undo form (same as px_closure_
 * new; the v0.6 one-time warning still guards enabled-undo misuse). */
px_closure*  px_closure_new_with_graph(
                 const char*      goal,
                 px_intent_kind   intent_kind,
                 px_action_fn     action,
                 px_eval_fn       evaluation,
                 void*            user,
                 px_graph*        graph);

/* v0.3: bind a graph to this closure for undo-via-graph.
 * After binding, if px_undo_is_enabled(), px_closure_trigger
 * will automatically snapshot affected Estimates before action.
 * See undo.c and ADR-0002.
 *
 * DEPRECATED since v0.7 (ADR-0019): the two-call form has an
 * ordering dependency the type system cannot enforce — the last
 * aggregate L2 leak. Prefer px_closure_new_with_graph; this stays
 * callable through the deprecation window (deprecation-registry.md;
 * the window's removal boundary is registered per ADR-0093). */
PX_DEPRECATED("since v0.7: use px_closure_new_with_graph (ADR-0019; see deprecation-registry.md)")
void         px_closure_bind_graph(px_closure* c, px_graph* g);

/* Trigger the closure with a payload. The payload is copied
 * internally and retrievable via px_closure_last_intent()
 * until the next trigger — this enables replay/serialization. */
void         px_closure_trigger(px_closure* c, void* payload, size_t size);

/* Replay a previously captured intent through this closure.
 *
 * ADR claim: "intent is a value, enables undo/redo/replay/AI agent driving".
 * This API closes that loop: capture an intent via
 * px_closure_last_intent(), then replay it later (or on another
 * closure with the same action signature).
 *
 * Replay runs the full trigger pipeline (action + perception +
 * evaluation + undo recording if bound). Combined with px_undo(),
 * this gives the classic undo→replay = redo pattern:
 *
 *   1. px_closure_trigger(c, &payload, sizeof(payload));  // apply
 *   2. px_intent captured = px_closure_last_intent(c);     // capture
 *   3. px_undo();                                          // revert
 *   4. px_closure_replay(c, captured);                      // redo
 *
 * Lifetime: replay copies the payload internally, so it is safe
 * to call even when `intent.payload` points into the closure's
 * own last_payload (the common case after px_closure_last_intent).
 * The caller does not need to copy first.
 *
 * For cross-closure replay (e.g., AI agent sends intent from
 * closure A to closure B), the caller is responsible for
 * ensuring B's action can interpret A's payload format. */
void         px_closure_replay(px_closure* c, px_intent intent);

/* Get the last triggered intent (for replay, logging, undo/redo). */
px_intent    px_closure_last_intent(const px_closure* c);

/* Get the closure's goal string (read-only; the M5 pilot's typed-command
 * record names WHAT was invoked). NULL for a null closure. */
const char*  px_closure_goal(const px_closure* c);

/* Has the goal been evaluated as achieved? */
bool         px_closure_evaluated(const px_closure* c);

/* ============================================================
 * Closure Feedback (Stage 17 — completing the interaction loop)
 *
 * Norman's 7 stages include Perception → Interpretation → Evaluation.
 * Planex's Closure had Action→State→Render but was missing the machine→user
 * feedback channel. These functions complete the loop.
 *
 * Feedback flow:
 *   1. User triggers Closure
 *   2. Action runs, changes Estimate
 *   3. px_closure_feedback() sets what the machine tells the user
 *   4. App reads feedback → a11y announces it, visual shows it
 *
 * Promise/Declare flow (machine-initiated):
 *   1. Machine calls px_closure_promise() — "I will do X"
 *   2. Async work happens
 *   3. Machine calls px_closure_declare() — "X is done"
 *   4. App reads status → updates UI accordingly
 * ============================================================ */

typedef enum {
    PX_CLOSURE_IDLE = 0,      /* not triggered yet */
    PX_CLOSURE_RUNNING,       /* action in progress (promise sent) */
    PX_CLOSURE_DONE,          /* completed successfully (declare sent) */
    PX_CLOSURE_FAILED,       /* failed */
} px_closure_status;

/* Set feedback text — what the machine tells the user after action.
 * Read by px_closure_feedback(). Automatically sent to a11y if available. */
void         px_closure_set_feedback(px_closure* c, const char* text);
const char*  px_closure_feedback(const px_closure* c);

/* Machine-initiated: promise to do something (async action started).
 * Sets status to RUNNING. Sets feedback to message. */
void         px_closure_promise(px_closure* c, const char* message);

/* Machine-initiated: declare that something is done.
 * Sets status to DONE. Sets feedback to message. */
void         px_closure_declare(px_closure* c, const char* message);

/* Machine-initiated: declare failure.
 * Sets status to FAILED. Sets feedback to message. */
void         px_closure_fail(px_closure* c, const char* message);

/* Get current status of the closure.
 * DEPRECATED in the v4 design (ADR-0012 Finding 3, registry entry
 * 1): illocutionary and perlocutionary status are distinct — the
 * v4 perlocution accessor retires this at the ABI break. Until
 * that boundary lands it remains the shipping way to read closure
 * status (callable, warning-marked per ADR-0093). */
PX_DEPRECATED("v4 design (ADR-0012 Finding 3): perlocution accessor replaces this at the ABI break (see deprecation-registry.md)")
px_closure_status px_closure_get_status(const px_closure* c);

/* Human-readable status name. */
const char*  px_closure_status_str(px_closure_status s);

/* Human-readable intent kind name (for debugging). */
const char*  px_intent_kind_str(px_intent_kind k);

/* Human-readable relation kind name (for debugging). */
const char*  px_rel_kind_str(px_rel_kind k);

/* ============================================================
 * Perception — 4th abstraction (machine → user direction)
 *
 * Per ADR-0005: Perception is a first-class abstraction covering
 * Norman's stages 5 (Perception) and 6 (Interpretation, user-side).
 * It is the denotation of state — how Estimates become perceivable.
 *
 * A perception is a pure function: it takes a set of Estimates as
 * input and returns a denotation (pixel buffer, a11y tree, log
 * string, etc.). Same inputs → same output, no side effects.
 *
 * Multiple perceptions can coexist for the same Estimates — one
 * for screen pixels, one for a11y, one for headless test snapshots.
 * This is the (c)-route validated by counter_denotative.c,
 * calculator_denotative.c, and counter_interactive.c.
 *
 * Phase 1 (this version): API exists, internally a registry stub.
 * Phase 2 (v0.3): runtime will auto-invoke perceptions when their
 * source Estimates change.
 * ============================================================ */

typedef struct px_perception px_perception;

/* A perception function: takes a set of Estimates as input,
 * returns a denotation (caller-owned).
 * Pure function: same inputs → same output, no side effects. */
typedef void* (*px_perceive_fn)(px_estimate* const* inputs, int n_inputs, void* user);

/* Create a perception. `name` is for debugging / a11y.
 * `inputs` is the array of Estimates this perception depends on.
 * The array is copied internally (caller may free it).
 * Returns NULL on failure. */
px_perception* px_perception_new(
    const char*     name,
    px_perceive_fn   fn,
    px_estimate**    inputs,
    int              n_inputs,
    void*            user);

void           px_perception_free(px_perception* p);

const char*    px_perception_name(const px_perception* p);

/* v0.6: register the destructor used to free cached representamens.
 * Perception fns are heterogeneous (px_fb*, char*, ...), so the
 * framework cannot guess how to free a denotation; the caller who
 * knows the type registers its destructor here. From then on, cache
 * overwrites, turn-boundary clears, and px_perception_free all free
 * the old value through it. NULL restores the v0.5 behavior (leak on
 * overwrite). Retires the documented v0.5 representamen leak for
 * perceptions that declare their denotation type.
 *
 * Ownership contract: once cached, the perception owns the
 * representamen; px_perception_invoke_single returns a borrowed
 * pointer valid until the next turn boundary. */
void           px_perception_set_free_fn(px_perception* p,
                                         void (*free_fn)(void*));

/* Phase 2 (v0.3): query API — which perceptions depend on a given Estimate?
 * Used by the app loop to know which perceptions to re-evaluate.
 * Returns heap-allocated array (caller frees) of matching perceptions.
 * *out_count is set to the number of matches (0 if none). */
px_perception** px_perceptions_for_estimate(const px_estimate* est, int* out_count);

/* Total registered perceptions (for debugging). */
int            px_perception_count(void);

/* v0.5 Phase 2: perceptions are now auto-invoked when their source
 * estimates change (px_estimate_set triggers invoke_for_estimate
 * internally). The three invoke_* operations below are kept as
 * DIAGNOSTIC seams — manual invocation is for testing/debugging
 * and for the px_loop's explicit view-refresh path. In normal
 * application code, you no longer need to call these.
 *
 * See docs/concepts/leak-budgets.md §4 for the L2 leak this retires
 * (the three ops previously "existed only because Phase 2 was not
 * wired up"; that is no longer their raison d'être). */

/* Invoke all registered perceptions. Calls each perception's fn
 * with its inputs and user. Returns the number of perceptions invoked.
 *
 * Diagnostic — auto-invocation handles the normal case (estimate
 * changes). Use this for: tests, benchmarks, explicit view refresh
 * outside a px_loop. */
int            px_perception_invoke_all(void);

/* Invoke a single perception's fn and return the produced
 * representamen. Used by px_loop_step to obtain the representamen
 * before calling px_perception_interpret.
 *
 * Returns NULL if p is NULL or p->fn is NULL. */
void*          px_perception_invoke_single(px_perception* p);

/* Invoke only perceptions that depend on the given Estimate.
 * More efficient than invoke_all when only one Estimate changed.
 * Returns the number of perceptions invoked.
 *
 * Diagnostic — auto-invoked by px_estimate_set when an estimate
 * changes. Use this for tests or for re-perceiving after a state
 * change that bypassed estimate_set (e.g. direct memory write). */
int            px_perception_invoke_for_estimate(px_estimate* est);

/* ============================================================
 * Undo via Relation graph (v0.3)
 *
 * Per ADR-0002: Relation's necessity is proven by undo-via-graph.
 * When a Closure triggers, we snapshot only the Estimates reachable
 * from that Closure via PX_REL_TRIGGERS edges. This is impossible
 * in Solid.js because Solid tracks dependencies per-effect, not as
 * a globally queryable graph.
 *
 * px_undo_record(closure): snapshots affected Estimates before action
 * px_undo(): restores the last snapshot
 * px_undo_count(): how many undo steps are available
 * px_undo_clear(): clears the undo history
 *
 * Redo (ADR-0029) is the same mechanism read backward — the
 * reverse stack the corpus P20 verdict named as the missing half.
 * ============================================================ */

/* Snapshot Estimates affected by a Closure (via TRIGGERS relation)
 * and push onto undo stack. Called by px_closure_trigger when
 * undo recording is enabled.
 * Returns the number of Estimates snapshotted, or -1 on error. */
int            px_undo_record(px_graph* g, px_closure* c);

/* Restore the last undo snapshot. Returns the number of Estimates
 * restored, or 0 if no undo available. */
int            px_undo(void);

/* Number of undo steps available. */
int            px_undo_count(void);

/* Clear all undo history. */
void           px_undo_clear(void);

/* Redo the last undone step. The mirror of px_undo: before
 * restoring, the state about to be overwritten is re-captured
 * onto the undo stack, so undo and redo toggle indefinitely
 * (state restoration — no closure action re-runs). Returns the
 * number of Estimates restored, or 0 if no redo available.
 * A new action (px_undo_record via px_closure_trigger) clears
 * the redo branch: history is linear (ADR-0029). */
int            px_redo(void);

/* Number of redo steps available. */
int            px_redo_count(void);

/* Clear the redo history only (the undo stack is untouched —
 * the mirror of what px_undo_clear does to the redo stack). */
void           px_redo_clear(void);

/* Enable/disable undo recording globally (default: disabled).
 * When disabled, px_closure_trigger does NOT call px_undo_record.
 * This avoids unnecessary snapshotting when undo is not needed. */
void           px_undo_set_enabled(bool enabled);
bool           px_undo_is_enabled(void);

/* ============================================================
 * Feedback — Closed-loop coupling (v0.4, ADR-0008)
 *
 * Feedback is the 5th essence category (per essence-derivation-v2.md).
 * It is the closed loop of:
 *
 *   intent → action → state change → perception → next intent
 *
 * Before v0.4, this loop was implicit — application code manually
 * called px_perception_invoke_for_estimate() after px_closure_trigger().
 * The loop existed structurally but was not first-class.
 *
 * v0.4 promoted the loop to first-class via `px_loop`.
 * v0.5 closed the implicit-seam gap: px_estimate_set now auto-invokes
 * dependent perceptions (Phase 2). The loop's role narrows to
 * audit + interpretant capture + replay (still essential).
 *
 * `px_loop` API:
 *
 *   1. px_loop_new(closure, perception) — bind intent side to view side
 *   2. px_loop_step(loop) — run one full iteration:
 *        a. if closure has pending intent: trigger it
 *        b. invoke perception (sees post-action state)
 *        c. record this iteration in the audit log
 *   3. px_loop_audit() — return the iteration history
 *   4. px_loop_pause() / px_loop_resume() — interrupt the loop
 *   5. px_loop_replay(audit, n) — replay the last n iterations
 *
 * Why this is essence, not feature:
 * - Heidegger: breakdown is the moment feedback fails — essence
 *   revealed by its absence
 * - Suchman: feedback is what makes action situated
 * - Math (CSP/statechart): loop/transition is primitive
 * - Norman: "to be in charge, the user must be informed" (feedback
 *   closes the gulf of evaluation)
 *
 * Without Feedback as first-class, Planex cannot:
 * - audit which perception fired after which trigger
 * - interrupt the loop (batch updates, modal blocking)
 * - replay trigger→perception sequences (testing, debugging)
 * - detect breakdown (perception failed to fire, loop stalled)
 * ============================================================ */

typedef struct px_loop px_loop;

/* Create a loop binding a Closure (intent side) to a Perception
 * (view side). The loop does NOT take ownership — caller still owns
 * both. Returns NULL on failure. */
px_loop*        px_loop_new(px_closure* c, px_perception* p);

void            px_loop_free(px_loop* loop);

/* Run one iteration of the loop. If `trigger_payload` is non-NULL,
 * triggers the closure first; then invokes the perception.
 * Returns 1 if perception ran, 0 if paused or skipped. */
int             px_loop_step(px_loop* loop,
                              void* trigger_payload,
                              size_t trigger_size);

/* Run one iteration WITHOUT triggering — useful for view-only refresh
 * after external state changes (e.g., animation tick). */
int             px_loop_step_view_only(px_loop* loop);

/* Pause/resume the loop. While paused, step() is a no-op. */
void            px_loop_pause(px_loop* loop);
void            px_loop_resume(px_loop* loop);
bool            px_loop_is_paused(const px_loop* loop);

/* Audit log: each iteration records (closure triggered? perception
 * invoked? timestamp). Returns the count, or fills `out` if non-NULL. */
typedef struct {
    bool   closure_triggered;
    bool   perception_invoked;
    /* v3 prototype: semantic dimensions of the loop's return edge. */
    bool   interpretant_constructed;  /* did interpret_fn run? */
    int    perlocution_kind;           /* PX_PERLOC_* or 0       */
    int    breakdown_transition;      /* 0=none, +1=entered,    */
                                       /* -1=recovered           */
    double timestamp_ms;
    /* v0.6: feedback-budget dimensions (the "instantly visible" half
     * of the feedback axiom, made measurable). iteration_ms is the
     * wall-clock duration of the step; budget_ms is the loop's
     * declared deadline (0 = none); budget_exceeded is
     * budget_ms > 0 && iteration_ms > budget_ms. */
    double iteration_ms;
    double budget_ms;
    bool   budget_exceeded;
    /* v0.7 Line 2 (budget as contract): propagation accounting — what
     * did PROPAGATION cost this step, as opposed to what the frame
     * cost? propagation_edges is the number of Relation-graph edges
     * examined during the step (undo snapshots, affordance queries,
     * dependency lookups — see px_relation_edges_walked());
     * propagation_depth is the deepest derived-recompute chain
     * observed since the previous audit entry was written (see
     * px_derive_depth_peak()). Both are zero for steps whose
     * propagation touches no graph and no deriveds — which is itself
     * an honest answer. */
    unsigned long long propagation_edges;
    int                propagation_depth;
} px_loop_audit_entry;

int             px_loop_audit_count(const px_loop* loop);
int             px_loop_audit_get(const px_loop* loop,
                                  px_loop_audit_entry* out,
                                  int max_entries);

/* v0.7 Line 2 (budget as contract): every loop has a budget by
 * DEFAULT — PX_LOOP_DEFAULT_BUDGET_MS (16ms, one 60fps frame), the
 * feedback axiom's deadline. A loop that ships without a deadline is
 * the Garnet/Amulet failure mode (propagation cost never measured is
 * never budgeted), so the default is finite; passing 0 remains the
 * EXPLICIT opt-out ("no deadline, on purpose"), not the silent
 * default. Negative values are clamped to 0.
 *
 * Every audit entry then carries iteration_ms / budget_ms /
 * budget_exceeded plus the v0.7 propagation dimensions — "was the
 * feedback timely, and what did propagation cost?" are queryable
 * facts, not hopes. An overrun is LOUD: warn-once on stderr in every
 * build, abort via assert when the library is compiled with
 * -DPX_DEBUG_BUDGET (strict mode). px_loop_budget_overruns() counts. */
#define PX_LOOP_DEFAULT_BUDGET_MS 16.0

void            px_loop_set_budget(px_loop* loop, double budget_ms);
double          px_loop_budget(const px_loop* loop);

/* v0.7: how many audit entries exceeded the budget so far. Pure
 * query; the warn-once stderr notice fires on the first only. */
int             px_loop_budget_overruns(const px_loop* loop);

/* v0.7 Line 2: propagation accounting, process-global counters.
 * px_relation_edges_walked() is the monotonic count of relation
 * edges examined by graph traversals since process start (the audit
 * entry records per-step deltas). px_derive_depth_peak() returns the
 * deepest derived-recompute chain observed since its previous call
 * (read-and-reset; px_loop_step calls it once per iteration). */
unsigned long long px_relation_edges_walked(void);
int                px_derive_depth_peak(void);   /* pure read */
void               px_derive_depth_reset(void);  /* explicit reset */

/* Replay the last `n` audit entries as a RECORDED INTENT STREAM
 * (v0.10.3, ADR-0084 — L4's open half closed): each entry replays
 * with the payload captured at ITS trigger time (a per-step copy
 * taken when the step ran), in chronological order — replaying
 * A,B,C runs A,B,C, not C,C,C. Entries that were view-only replay
 * as view-only (perception fires, no trigger). Useful for
 * testing/debugging/time travel. Returns the count replayed. */
int             px_loop_replay(px_loop* loop, int n);

/* Clear audit log. */
void            px_loop_audit_clear(px_loop* loop);

/* ============================================================
 * Layout — Relation-driven (Stage 18: kernel fix)
 *
 * Before: developer hand-writes coordinates in render().
 * After: Relation graph drives layout — BESIDE = horizontal,
 *        CONTAINS = parent/child, stacked = vertical.
 *
 * Helpers for common layouts (no full constraint solver yet):
 * ============================================================ */

/* Place a rect to the right of prev_rect. */
px_rect px_layout_beside(px_rect prev, int width, int gap);

/* Place a rect below prev_rect. */
px_rect px_layout_below(px_rect prev, int height, int gap);

/* Center a rect in a container. */
px_rect px_layout_center(px_rect container, int w, int h);

/* ============================================================
 * Budgeted relaxation solver (v0.10, ADR-0067 — the C6 leg
 * promoted to the public surface; audit gap B4 closed: the
 * solver and the layout semantics finally meet on the public API).
 *
 * Model (the Cassowary-shaped two-tier discipline — Badros/Borning/
 * Stuckey, TOCHI 2001's hard/soft separation — in the repo's own
 * budget idiom; NOT a simplex port; the C6 battery's S1-S5
 * pre-registered assertions are the contract):
 *   - HARD tier (checked, never relaxed): the relation
 *     invariants — non-adjacent boxes must not overlap (1px
 *     separation), children stay inside parents. A layout that
 *     still violates them after solve returns 0 (not converged)
 *     with the best-so-far arrangement delivered anyway
 *     (degrade-don't-delay, S5).
 *   - SOFT tier (relaxed under budget): overlap resolution moves
 *     boxes apart one separation step per pass; budget_steps is
 *     the fidelity dial — tighter budget = cheaper, lower-fidelity
 *     solution, returned immediately (never deferred).
 *
 * Semantics contract (C6's S3): the arrangement in the caller's
 * array is the single truth — the solver folds it into place in
 * one deterministic call (same input + same budget = same output).
 * ============================================================ */

typedef struct {
    px_rect  box;      /* IN: initial geometry; OUT: solved */
    int      parent;  /* index of parent box, -1 = none (nest tier) */
} px_layout_box;

/* Solve (in place) the box arrangement under the two-tier model.
 * Returns 1 = converged within budget (hard tier holds + zero
 * residual overlaps); 0 = budget exhausted or structurally
 * infeasible (relaxed degradation — OUT is best-so-far).
 * budget_steps <= 0 is clamped to 1 (the cheapest honest pass). */
int px_layout_solve(px_layout_box* boxes, int n, int budget_steps);

/* ============================================================
 * Render — Stage 1 helper (not a new abstraction!)
 *
 * Render is conceptually a *Closure* that consumes Relation graph +
 * Estimates and produces pixels. It does NOT add a 4th abstraction;
 * it's a view onto the 3 existing abstractions.
 *
 * See planex/fb.h for framebuffer API (fill_rect / draw_text / save_bmp).
 * ============================================================ */

#include "planex/fb.h"

/* ============================================================
 * Window — Stage 2 (X11 backend; Stage 3+ adds Win32/Cocoa)
 *
 * A window owns a framebuffer; backends copy fb to native surface.
 * Same Relation + Estimate + Closure pipeline works on any backend.
 *
 * See planex/window.h for window + event API.
 * ============================================================ */

#include "planex/window.h"

/* Accessibility (Stage 16) — screen reader support.
 * See planex/a11y.h for role/state/announce API. */
#include "planex/a11y.h"

/* ============================================================
 * v3 PROTOTYPE — essence derivation v3 (Path B)
 *
 * Per docs/concepts/essence-derivation-v3.md, v2 sampled only 6
 * traditions and missed 3 (semiotics, cybernetics, perlocutionary
 * pragmatics), which surfaces 4 essence categories Planex v0.4
 * does not first-class cover:
 *   - Interpretant (Peirce triad's third term)
 *   - Perlocution (Searle speech-act level 3)
 *   - Breakdown (Heidegger Zuhandenheit / Winograd-Flores / Dourish)
 *   - 3-place Relational-ontology (Situatedness; actor parameter)
 *
 * Path B (recommended in v3 doc) keeps v0.4's 5 abstractions,
 * augments Closure/Perception/Relation internally, and adds a
 * 6th abstraction px_breakdown. This header section is the
 * prototype API — implementing only this much validates that
 * the v3 essence categories are expressible in Planex's C17,
 * zero-dependency style without breaking v0.4 ABI for callers
 * that stick to the old API surface.
 *
 * Status: prototype, not yet canonical. See ADR-0009 (Proposed)
 * and essence-derivation-v3.md Part V for the design rationale.
 * ============================================================ */

/* ---------- Actor (first-class struct, NOT an abstraction) --------
 * The Actor is the human (or AI agent) whose situational relation
 * to the system gives the boundary meaning. Per Suchman, Heidegger,
 * Maturana: UI cannot be defined without the actor. But the actor
 * is a parameter to Relation/Breakdown/Perlocution/Interpretant,
 * not itself an essence abstraction.
 */
typedef struct px_actor px_actor;

px_actor*    px_actor_new(const char* id, void* user_data);
void         px_actor_free(px_actor* a);
const char*  px_actor_id(const px_actor* a);
void*        px_actor_user_data(const px_actor* a);

/* ---------- Relation: 3-place variant ----------------------------
 * px_declare_for accepts an actor parameter; the old px_declare
 * is preserved as a wrapper that passes actor=NULL (universal).
 * NULL actor means the relation holds for all actors; non-NULL
 * means it holds only for that actor (situated).
 */
px_relation* px_declare_for(px_graph* g, void* a, px_rel_kind kind,
                            void* b, px_actor* actor);

/* Query: relations of `kind` that hold for `actor` (NULL=universal).
 * Relations declared with actor=NULL match every actor query;
 * relations declared with a specific actor only match that actor. */
px_node_list px_query_for(px_graph* g, void* node, px_rel_kind kind,
                          px_actor* actor);

/* ---------- Closure: perlocution sub-API -------------------------
 * Perlocution is the *effect* of the system's utterance on the
 * actor's mental state — distinct from closure_status (operational)
 * and from intent_kind (illocutionary force of the actor's input).
 * E.g. "Saved successfully" (INFORM) vs "Saved. 3 fields were
 * auto-corrected." (INFORM + surprise) vs "Validation failed"
 * (ALERT) are three different perlocutionary outcomes even when
 * status=DONE in all cases.
 */
typedef enum {
    PX_PERLOC_UNSPECIFIED = 0,
    PX_PERLOC_INFORM,      /* "now you know X"             */
    PX_PERLOC_PERSUADE,    /* "now you should believe X"  */
    PX_PERLOC_REASSURE,    /* "now you need not worry"    */
    PX_PERLOC_ALERT,       /* "now you should attend"      */
    PX_PERLOC_FRUSTRATE,   /* "now you may give up"        */
    PX_PERLOC_SURPRISE,    /* "now you should re-evaluate" */
    PX_PERLOC_COUNT
} px_perlocution_kind;

void                  px_closure_set_perlocution(px_closure* c,
                                                  px_perlocution_kind kind,
                                                  const char* outcome_text);
px_perlocution_kind   px_closure_perlocution_kind(const px_closure* c);
const char*           px_closure_perlocution_text(const px_closure* c);
const char*           px_perlocution_kind_str(px_perlocution_kind k);

/* ---------- Perception: interpretant sub-API ---------------------
 * The system's intended interpretant is what the system *wanted*
 * the actor to take the representamen to mean. Optionally, an
 * interpret_fn predicts the actor's actual interpretant given
 * the representamen + actor (Layer 5 hook; NULL = no prediction).
 *
 * The loop's audit records interpretant_constructed=true iff an
 * interpret_fn was registered and successfully returned a non-NULL
 * interpretant for this iteration.
 */
typedef void* (*px_interpret_fn)(void* representamen,
                                  px_actor* actor,
                                  void* user);

void          px_perception_set_intended_interpretant(px_perception* p,
                                                       const char* semantics);
void          px_perception_set_interpret_fn(px_perception* p,
                                              px_interpret_fn fn,
                                              void* user);
const char*   px_perception_intended_interpretant(const px_perception* p);

/* Invoke the registered interpret_fn for this perception + actor.
 * Called by px_loop_step after the perceive fn produced a
 * representamen. Returns the interpretant, or NULL if no
 * interpret_fn is registered or it returned NULL. */
void*         px_perception_interpret(px_perception* p,
                                       void* representamen,
                                       px_actor* actor);

/* v0.9: register the destructor for interpretants produced by the
 * interpret_fn — px_perception_set_free_fn's sibling (the v0.6
 * precedent, applied to the interpretant product). The LOOP's
 * fire-and-forget consumer (px_loop_step, which records only
 * WHETHER an interpretant was constructed) frees the product
 * through it; a direct caller of px_perception_interpret owns the
 * product either way. NULL (the default) keeps the documented
 * prototype behavior — the product is caller-managed. */
void          px_perception_set_interpret_free_fn(px_perception* p,
                                                    void (*free_fn)(void*));

/* ---------- px_loop: extended audit + breakdown integration -------
 * Mark this iteration as having triggered a breakdown transition
 * (+1 entered, -1 recovered). The next px_loop_step will record
 * the transition in its audit entry's breakdown_transition field.
 */
void          px_loop_mark_breakdown(px_loop* loop, int transition,
                                      const char* reason);

/* ---------- Breakdown (v3 prototype, never admitted) ------------
 * Per Heidegger Zuhandenheit/Vorhandenheit, Winograd/Flores
 * breakdown-recovery, Dourish embodiment, Suchman situatedness:
 * a UI that cannot break down is not a UI. Breakdown is the moment
 * the boundary becomes visible to the actor.
 * (v3's "6th abstraction" claim was never admitted — the canonical
 * 6th is intent compilation, ADR-0017; see ADR-0009/ADR-0010.)
 *
 * This abstraction records *semantic* breakdown — the actor's
 * interpretant no longer matches the system's representamen —
 * distinguished from operational loop stall (which px_loop audit
 * captures via perception_invoked=false).
 *
 * A Breakdown is *per actor* (A's breakdown is not B's) and has
 * a *recovery path*. Recovery can be actor-driven (the user figures
 * it out) or system-driven (undo, explanation, adaptation).
 */
typedef struct px_breakdown px_breakdown;

typedef enum {
    PX_BD_NONE = 0,
    PX_BD_INTERPRETANT_MISMATCH,  /* actor misread representamen */
    PX_BD_AFFORDANCE_LOST,          /* tool stopped withdrawing    */
    PX_BD_LOOP_STALL,               /* semantic loop broke          */
    PX_BD_SITUATION_SHIFT,           /* situation changed, old
                                         relations no longer hold   */
    PX_BD_COUNT
} px_breakdown_kind;

px_breakdown* px_breakdown_record(px_actor* actor,
                                    px_breakdown_kind kind,
                                    const char* reason,
                                    void* related);
void          px_breakdown_recover(px_breakdown* b, const char* how);
int           px_breakdown_count(const px_actor* actor);
px_breakdown* px_breakdown_get(px_actor* actor, int idx);
const char*   px_breakdown_reason(const px_breakdown* b);
const char*   px_breakdown_kind_str(px_breakdown_kind k);
bool          px_breakdown_is_recovered(const px_breakdown* b);

/* Bridge to Relation: a breakdown declares PX_REL_PRESENTS_FOR
 * for the related node + actor, marking the node as present-to-hand
 * (it has broken down for this actor). */
void          px_breakdown_to_relation(px_breakdown* b, px_graph* g,
                                         void* node);

/* ============================================================
 * Interaction — the 7th canonical abstraction: a continuous
 * interaction process (promoted v0.7 by ADR-0018; landed in v0.6
 * as the Option-B prototype of ADR-0016)
 *
 * ADR-0006 deferred the continuous-interaction
 * abstraction to v1.0+ pending evidence; hover_drag_4abs.c supplied
 * that evidence ("INTOLERABLE for complex gesture/touch UIs").
 * The prototype kept its landing promise — the then-canonical
 * abstractions were untouched — and v0.7 promoted it: promotion
 * adds status, not API (ADR-0018).
 *
 * What it models: a process with identity, trajectory, and outcome.
 *
 *     begin(ev) → sample(ev)* → commit(ev) | cancel(reason)
 *
 * vs the existing abstractions (orthogonality):
 *   - Estimate  = persistent state ("state with time + uncertainty").
 *                 An interaction is NOT state: it has bounded
 *                 lifetime and an outcome. Samples do NOT notify
 *                 observers or auto-invoke perceptions — the 60Hz
 *                 hot path is inert. This is what kills the
 *                 hover_drag_4abs.c HACKs 1-3 (mouse position as
 *                 Estimate = observer fan-out per mouse move).
 *   - Closure   = discrete speech act (ASSERT/REQUEST/...). An
 *                 interaction is not an act but a PROCESS that
 *                 RESOLVES to an act at commit — bridged via
 *                 px_interaction_on_commit / the phase hook. This
 *                 kills HACKs 4-5 ("begin drag" as REQUEST, mouse
 *                 move as EXPRESS).
 *   - Perception = pure function. An interaction is mutable — the
 *                 only Planex object allowed to change per-sample
 *                 without notification. Perceptions may READ the
 *                 current sample (via user data) as an input.
 *   - Relation  = graph. Interactions participate in relations
 *                 like any node (e.g. region AFFORDS interaction,
 *                 interaction TRIGGERS closure).
 *
 * Denotational semantics: an interaction denotes a trajectory
 * [t0..tn] → Sample plus an outcome ∈ {committed, cancelled}.
 * Queries are pure functions of that trajectory.
 *
 * Traditions sampled (see ADR-0016 for the full derivation):
 *   - Garnet Interactors (Myers 1990) — interaction technique as object
 *   - CSP process algebra (Hoare) — prefix + choice: P = begin→P', commit⊕cancel
 *   - Statecharts (Harel) — the missing "do action" of ongoing activity
 *   - Direct manipulation (Shneiderman 1983) — "continuous representation,
 *     incremental actions" — the process IS the unit
 *   - FRP (Elliott) — Behavior covers continuous values, not
 *     bounded processes with outcomes (the gap this fills)
 * ============================================================ */

typedef struct px_interaction px_interaction;

/* Lifecycle phase of a process. IDLE→BEGAN→ACTIVE→(COMMITTED|CANCELLED)
 * is the only legal progression; terminal ops are idempotent no-ops
 * after the first call. */
typedef enum {
    PX_INT_IDLE = 0,
    PX_INT_BEGAN,       /* begin() called, no samples yet            */
    PX_INT_ACTIVE,      /* at least one sample appended              */
    PX_INT_COMMITTED,   /* ended successfully — outcome = committed  */
    PX_INT_CANCELLED    /* aborted — outcome = cancelled             */
} px_int_phase;

const char* px_int_phase_str(px_int_phase p);

/* A single sample. Deliberately a value type with no pointers —
 * samples are data, not objects. Channels:
 *   x, y   — primary 2D channel (pointer position, touch point)
 *   value  — generic scalar channel (pressure, angle, wheel ticks)
 *   button — button/key id carried through the process (0 = none)
 *   flags  — app-defined bit flags (e.g. modifier keys)          */
typedef struct {
    double   t_ms;      /* timestamp: px_now_ms() or app clock */
    double   x, y;
    double   value;
    int      button;
    unsigned flags;
} px_int_sample;

/* Phase-transition callback. Called at begin/commit/cancel ONLY —
 * never per sample. This is the process→intent compilation point:
 * the hook inspects the trajectory (px_interaction_*) and triggers
 * the Closure the process resolves to. */
typedef void (*px_int_hook)(px_interaction* it, px_int_phase phase, void* user);

/* Create an interaction that can retain `capacity` samples (ring
 * buffer; oldest are overwritten when full, total count is kept).
 * capacity <= 0 uses 32. Returns NULL on failure. */
px_interaction* px_interaction_new(const char* name, int capacity);
void            px_interaction_free(px_interaction* it);
const char*     px_interaction_name(const px_interaction* it);

/* Feed the process. sample() auto-begins an IDLE interaction.
 * Terminal ops after the first are no-ops. commit()/cancel() fire
 * the phase hook and the bound bridge (below). cancel() records a
 * reason string (queryable; NULL = "(none)"). */
void            px_interaction_begin(px_interaction* it);
void            px_interaction_sample(px_interaction* it, const px_int_sample* s);
void            px_interaction_commit(px_interaction* it);
void            px_interaction_cancel(px_interaction* it, const char* reason);

/* Rearm a process for its next gesture (v0.8 Line 2). begin() on a
 * terminal process is a no-op by design — the outcome is decided —
 * so a process that AFFORDS a region (a stable edge target) needs an
 * explicit rearm: phase -> IDLE, trajectory cleared, cancel reason
 * cleared. KEEPS everything bound: name, capacity, the phase hook,
 * the commit/cancel closures + payload, the phase estimate. Fires no
 * transition (rearm is not an outcome). Idempotent on IDLE. */
void            px_interaction_reset(px_interaction* it);

/* Pure queries. */
px_int_phase        px_interaction_phase(const px_interaction* it);
const char*         px_interaction_cancel_reason(const px_interaction* it);
const px_int_sample* px_interaction_last(const px_interaction* it);   /* NULL if none */
int                 px_interaction_stored(const px_interaction* it);  /* ≤ capacity */
int                 px_interaction_total(const px_interaction* it);   /* since begin */
const px_int_sample* px_interaction_at(const px_interaction* it, int i); /* 0 = oldest stored */

/* Derived measures over the retained trajectory (pure, O(stored)).
 * duration = last.t - first-stored.t; displacement = |last - first|;
 * path_length = Σ |s[i+1] - s[i]|; velocity = |last - prev| / Δt
 * (0 when fewer than two samples or Δt <= 0). */
double          px_interaction_duration_ms(const px_interaction* it);
double          px_interaction_displacement(const px_interaction* it);
double          px_interaction_path_length(const px_interaction* it);
double          px_interaction_velocity(const px_interaction* it);

/* Bridge 1 — phase hook: the process→intent compilation point. */
void            px_interaction_on_phase(px_interaction* it, px_int_hook fn, void* user);

/* Bridge 2 — commit/cancel resolve to Closure triggers (discrete
 * intents). The payload is copied at BIND time (intent-as-value:
 * the payload becomes part of last_intent and is replayable).
 * Pass NULL/0 for closures whose action reads the interaction via
 * its user pointer instead. */
void            px_interaction_on_commit(px_interaction* it, px_closure* c,
                                         void* payload, size_t payload_size);
void            px_interaction_on_cancel(px_interaction* it, px_closure* c);

/* Bridge 3 — publish the phase to an Estimate at TRANSITIONS only
 * (never per sample). The estimate is set to (double)phase:
 * IDLE=0, BEGAN=1, ACTIVE=2, COMMITTED=3, CANCELLED=4. This is the
 * ONLY sanctioned path from interaction to Estimate — the seam that
 * keeps "process" from being conflated with "state". The estimate's
 * lifetime is the caller's responsibility. */
void            px_interaction_publish_phase(px_interaction* it, px_estimate* est);

/* ============================================================
 * M6 — the mounting model (ADR-0095, the mechanism redesign):
 * interactors are behavior machines mounted on presentation
 * objects. One machine may serve many objects; one object may
 * accept many machines. Dispatch is TRANSITION-ONLY — begin/commit
 * drive the machine only through a mounted object; an unmounted
 * object drives nothing (zero work: no phase move, no entry).
 * Sampling stays inside the machine and consults no registry
 * (zero work on the sample hot path). Mount bindings survive
 * rearm (they are bindings, not cycle state).
 * ============================================================ */
/* Mount the machine on `object` (idempotent: re-mounting is a
 * no-op that keeps the count). Returns 0 on success, -1 on null
 * args. */
int px_interaction_mount(px_interaction* it, const char* object);

/* Remove the binding. Returns 0 if it was mounted, 1 if the
 * object was not mounted, -1 on null args. */
int px_interaction_unmount(px_interaction* it, const char* object);

/* How many objects currently mount this machine. */
int px_interaction_mount_count(const px_interaction* it);

/* Is `object` mounted on this machine? 1/0. */
int px_interaction_mounted(const px_interaction* it, const char* object);

/* Transition-only dispatch: drive the machine's begin/commit
 * THROUGH `object`. Returns 1 if dispatched (the machine moved —
 * its own transition entry, per the ADR-0018 discipline), 0 if the
 * object is not mounted (no phase move, no entry — zero work),
 * -1 on null args. */
int px_interaction_dispatch_begin(px_interaction* it, const char* object);
int px_interaction_dispatch_commit(px_interaction* it, const char* object);

/* ============================================================
 * Intent compilation — the 6th canonical abstraction (promoted v0.7
 * by ADR-0017): region + affordance query
 *
 * A px_region is pure data (geometry + label) — NOT an abstraction.
 * It exists to be the `a` node of an AFFORDS relation:
 *
 *     px_declare(g, region, PX_REL_AFFORDS, closure);
 *
 * px_afford_at(g, x, y) then answers "which affordance contains
 * (x, y)?" — the missing compile step from PHYSICAL event to
 * SEMANTIC intent (hit-testing as a graph query, per the audit
 * finding that on_click(ev.x, ev.y) raw-coordinate dispatch
 * outsources Norman's execution-gulf translation to every app).
 *
 * Region registry: regions are process-global (like perceptions);
 * px_region_at / px_afford_at scan most-recently-declared-first, so
 * later declarations are "on top" (z-order by declaration order).
 * ============================================================ */

typedef struct px_region px_region;

px_region*  px_region_new(px_rect r, const char* label);
void        px_region_free(px_region* r);
px_rect     px_region_rect(const px_region* r);
const char* px_region_label(const px_region* r);
void        px_region_set_rect(px_region* r, px_rect rect); /* re-layout in place */

/* Which region contains (x, y)? Topmost (latest-declared) wins.
 * NULL if none. Pure query over the registry. */
px_region*  px_region_at(double x, double y);

/* Intent compilation: the closure afforded at (x, y). Finds the
 * topmost containing region, then queries `g` for (region
 * AFFORDS closure) edges; returns the first closure found, NULL
 * if none. The caller triggers it with a semantic payload. */
px_closure* px_afford_at(px_graph* g, double x, double y);

/* ============================================================
 * v0.7 (Line 1) — compiled pointer intents (app-level routing)
 *
 * px_afford_compile is the routing half of intent compilation:
 * the window-free step px_app_run runs when a px_app_desc sets
 * `intent_graph`. A pointer-down at (x, y) resolves against the
 * region registry + the graph's AFFORDS edges; if it lands on an
 * afforded closure, that closure triggers with a px_pointer_intent
 * payload — the app never sees a raw coordinate.
 *
 * The payload is a VALUE by construction: the region label is
 * embedded (not pointed to), so the intent survives capture,
 * serialization, and px_closure_replay. x/y/button ride along as
 * context for the closure's action — they are payload, not the
 * routing key (the routing key was the region).
 * ============================================================ */

/* Matches the label capacity of px_region (see hit.c). */
#define PX_REGION_LABEL_MAX 64

typedef struct {
    double x;     /* pointer x at the event — context, not routing key */
    double y;     /* pointer y at the event — context, not routing key */
    int    button;/* 1=left 2=middle 3=right — meaning is the closure's */
    char   region[PX_REGION_LABEL_MAX]; /* topmost region's label, embedded */
} px_pointer_intent;

/* Compile a pointer-down into (closure, payload). Returns the
 * afforded closure and fills *out; returns NULL (and zeroes *out)
 * when the position hits no region or the region affords nothing
 * — the caller then falls back to raw-coordinate dispatch.
 * Window-free and backend-free by design: the compile step is a
 * pure function of (registry, graph, x, y), so it is testable
 * without a display (tests/test_v07.c section A). */
px_closure* px_afford_compile(px_graph* g, double x, double y,
                              int button, px_pointer_intent* out);

/* ============================================================
 * v0.8 (Line 1) — compiled keyboard intents (the second channel)
 *
 * v0.7 proved the type drives routing for the POINTER channel.
 * The channel axiom (A6) demands the same graph serve every
 * channel; until v0.8 the keyboard had no compile step — a
 * keyboard user could not be served by intent compilation at
 * all (limitations L15a).
 *
 * The focus ring is DERIVED, not declared: a region joins the
 * ring by affording at least one compiled form — a closure OR a
 * process (v0.9, ADR-0034: the arrow channel needed the ring to
 * reach process-only regions; before that the ring honestly
 * excluded them, recorded in ADR-0021 CAVEATS) — the AFFORDS
 * edges the app already declared. Ring order is region CREATION
 * order — the app-declared order, read forward; the z-order scan
 * is the same registry read backward. No layout-derived ordering:
 * layout is Perception's business, not Relation's.
 *
 * The same resolution rule as pointer compiles applies to a
 * region with several AFFORDS edges: last-declared-first (pinned
 * in tests/test_v07.c a7) — one ring, one rule.
 * ============================================================ */

/* The keyboard intent value — same value contract as
 * px_pointer_intent: the region label is EMBEDDED so the intent
 * survives capture/replay after the region is freed; the key is
 * context for the closure's act, not a routing key (the routing
 * key was the focused region). */
typedef struct {
    char region[PX_REGION_LABEL_MAX]; /* focused region's label, embedded */
    int  key;    /* activating key ('\r', '\n', ' ') — context, not key */
} px_key_intent;

/* The focus ring, in creation order.
 *
 *   px_afford_focus_first(g)  — the first focusable region, NULL
 *                               if the ring is empty
 *   px_afford_focus_next(g, r)  — r's successor; wraps (last -> first)
 *   px_afford_focus_prev(g, r)  — r's predecessor; wraps (first -> last)
 *
 * `from` == NULL starts at the ring's head (the Tab-from-nowhere
 * semantics: the first Tab focuses the first focusable region).
 * A `from` that is freed, or affords nothing (not on the ring),
 * is treated as nowhere: the head is returned. All three are
 * pure queries over (registry, graph) — window-free, testable
 * headless (tests/test_v08.c section A). */
px_region* px_afford_focus_first(px_graph* g);
px_region* px_afford_focus_next(px_graph* g, px_region* from);
px_region* px_afford_focus_prev(px_graph* g, px_region* from);

/* Compile a keyboard activation on the focused region: same
 * resolution as a pointer-down compile, but the routing key is
 * the focus, not a position. Returns the afforded closure and
 * fills *out; returns NULL (and zeroes *out) when `focused` is
 * NULL, freed, or affords nothing — the caller then falls back
 * to the raw-key callback. Window-free by design. */
px_closure* px_afford_compile_focus(px_graph* g, px_region* focused,
                                    int key, px_key_intent* out);

/* ============================================================
 * v0.9 (ADR-0034) — the keyboard process form: the arrow
 * adjustment compile
 *
 * The channel×form matrix's last desktop cell: the pointer
 * channel compiles both forms (closure, ADR-0017; process,
 * ADR-0021), the keyboard channel compiled one (closure,
 * ADR-0020), the wheel channel compiles the estimate form
 * (ADR-0031). What did not exist is the keyboard's continuous
 * form: arrow-key adjustment (ADR-0021 CAVEATS registered the
 * debt: "arrow-key adjustment is unmodeled, and process-only
 * regions are honestly absent from the focus ring until it
 * exists").
 *
 * The SAME AFFORDS edge the pointer process form reads —
 *
 *     px_declare(g, slider_region, PX_REL_AFFORDS, slider_drag);
 *
 * — also serves the keyboard: an arrow key on the FOCUSED region
 * (the keyboard channel's routing key, ADR-0020's precedent)
 * compiles to the SAME process object. One control, two
 * channels, one graph — the dual-channel evidence is
 * examples/designer_tools.c.
 *
 * The dual-form rule does NOT cross to the keyboard: on a region
 * affording both a closure and a process, Enter/Space compiles
 * the closure and arrows compile the process — the pointer's
 * process-owns-the-down rule exists because one button press is
 * ambiguous (tap vs drag); the keyboard's key classes are
 * disjoint BEFORE the press. No ambiguity, no resolution needed.
 * ============================================================ */

/* The adjustment intent value — the compile product of the
 * keyboard process form. Same value contract as the pointer, key,
 * drag, and wheel intents: the region label is EMBEDDED so the
 * intent survives capture and replay after the region is freed;
 * the named key is payload (which arrow the app reads is app
 * semantics — direction, step size, RTL flipping are all
 * app-side, the ADR-0031 unit-conversion split), never a routing
 * key (the routing key was the focus). */
typedef struct {
    char region[PX_REGION_LABEL_MAX]; /* focused region's label, embedded */
    int  key;    /* PX_KEY_UP/DOWN/LEFT/RIGHT — payload, not routing */
} px_adjust_intent;

/* Compile an arrow key on the focused region into (process,
 * payload) — the keyboard process form. Resolves the focused
 * region's last-declared AFFORDS edge whose target is a
 * px_interaction (the last-declared-first rule, the pointer
 * process form's sibling). Returns the afforded process and
 * fills *out; returns NULL (and zeroes *out) when `focused` is
 * NULL, freed, or affords no process — the caller then falls
 * back to the raw-key callback. Window-free by design
 * (tests/test_v08.c section H). */
px_interaction* px_afford_compile_focus_process(px_graph* g,
                                                 px_region* focused,
                                                 int key,
                                                 px_adjust_intent* out);

/* ============================================================
 * v0.8 (Line 2) — the process form: drag-begin afford
 *
 * L15b (the drag-begin seam), recorded at v0.7 promotion time
 * by ADR-0017/0018: the afford graph compiled pointer-downs to
 * CLOSURES for discrete acts, while a drag was begun by the app
 * hand-wiring on_mouse_move/on_mouse_up into a px_interaction.
 * A region's drag-ability was not graph data.
 *
 * The retire: the SAME relation serves a second resolution form.
 * An AFFORDS edge whose target is a px_interaction —
 *
 *     px_declare(g, slider_region, PX_REL_AFFORDS, slider_drag);
 *
 * — resolves a pointer-down to a PROCESS (the inert-trajectory
 * machine), not to a one-shot closure. One relation, two forms:
 * the target's kind selects the form, so there is no second
 * affordance vocabulary (Gibson's affordance is one concept;
 * discrete-vs-process is a property of the afforded action, not
 * of the relation).
 *
 * Kind discrimination is registry-backed: interactions and
 * closures are process-global registered objects (like regions
 * and perceptions), and px_is_interaction / px_is_closure answer
 * by pointer identity — no type punning on void* nodes.
 *
 * Dual-form regions: a region affording BOTH closures and a
 * process resolves the DOWN to the process. The press is
 * genuinely ambiguous (tap vs drag); only the trajectory
 * resolves it — the tap is a small-displacement COMMIT, and the
 * process's own bridges (on_commit / the phase hook) reach the
 * discrete act. Regions affording only closures keep the v0.7
 * immediate-trigger semantics, unchanged.
 * ============================================================ */

/* The drag-begin intent value — the compile product of the
 * process form. Same value contract as px_pointer_intent /
 * px_key_intent: the region label is EMBEDDED so the intent
 * survives capture and replay after the region is freed. The
 * press position and button ride along as context — they are
 * payload, not routing keys (the routing key was the region). */
typedef struct {
    char   region[PX_REGION_LABEL_MAX]; /* pressed region's label, embedded */
    double x;     /* press x — context (seeds the first trajectory sample) */
    double y;     /* press y — context                                   */
    int    button;/* press button — context; the process's begin hook may
                   * cancel on it (button policy is the app's, not the
                   * framework's)                                        */
} px_drag_intent;

/* Compile a pointer-down into (process, payload) — the process
 * form of intent compilation. Resolves the topmost containing
 * region's last-declared AFFORDS edge whose target is a
 * px_interaction. Returns the afforded process and fills *out;
 * returns NULL (and zeroes *out) when the position hits no
 * region or the region affords no process. Window-free and
 * backend-free by design (tests/test_v08.c section E). */
px_interaction* px_afford_compile_process(px_graph* g, double x, double y,
                                          int button, px_drag_intent* out);

/* Does this region afford a process in `g`? The pure graph
 * query behind drag-ability-as-data — the reader the a11y
 * projection (PX_A11Y_STATE_DRAGGABLE) and the corpus evidence
 * use. A region affording only closures answers false (its acts
 * are discrete; the down keeps v0.7 semantics). */
bool px_region_affords_process(px_graph* g, const px_region* r);

/* Does this region afford at least one closure in `g`? The
 * closure-form sibling of px_region_affords_process — the pure
 * graph query behind focusability (the focus-ring rule, ADR-0020)
 * and behind the affordance hint renderer's closure outline
 * (fb.h, ADR-0030). Same discipline as the process form: a
 * registry-backed kind predicate (px_is_closure) — no type punning
 * on void* nodes. */
bool px_region_affords_closure(px_graph* g, const px_region* r);

/* ============================================================
 * v0.9 (Line 1) — the wheel form: adjustment intent compilation
 * (ADR-0031)
 *
 * L16/ADR-0022's census left ONE desktop event class raw-only:
 * the wheel. Pointer, keyboard, and drag events compile; the
 * wheel bypassed the intent pipeline — unserializable,
 * unreplayable, unaudited — routed through the raw
 * on_wheel(x, y, dy) callback alone.
 *
 * The compile form follows the target-kind principle ADR-0021
 * pinned ("the target's kind selects the form; there is no
 * second affordance vocabulary"): an AFFORDS edge whose target
 * is a live px_estimate —
 *
 *     px_declare(g, list_region, PX_REL_AFFORDS, list_offset);
 *
 * — means "this region affords wheel ADJUSTMENT of this
 * estimate". One relation, three forms: closure targets compile
 * presses (discrete acts), interaction targets compile drags
 * (processes), estimate targets compile wheels (continuous
 * adjustment of view state). Discrete-vs-process-vs-adjustment
 * is a property of the afforded action, not of the relation —
 * Gibson's affordance stays ONE concept.
 *
 * Resolution differs from the closure form in one deliberate
 * way: the wheel SCANS DOWN the z-order. A press belongs to the
 * topmost object (you press the item you see); a wheel
 * adjustment belongs to the scrollable CONTAINER under the
 * cursor — wheel events bubble in every major toolkit, and the
 * z-scan-down is bubbling expressed as one registry pass. The
 * first containing region (topmost first) affording an
 * estimate receives the wheel.
 *
 * The unit conversion stays the app's: delta arrives in ticks;
 * the estimate's value domain (pixels, items, zoom factor) is
 * app-defined, and the meaning of modifiers (Ctrl = zoom) is app
 * knowledge. The compile step translates WHERE the gesture
 * lands; the hook decides what the ticks mean — the same
 * division px_pointer_intent already draws (the label is
 * semantic; the coordinates are payload).
 * ============================================================ */

/* The wheel intent value — same value contract as the pointer /
 * key / drag intents: the region label is EMBEDDED so the
 * intent survives capture and replay after the region is
 * freed. The ticks and modifiers ride along as context —
 * payload for the adjusting code, never routing keys (the
 * routing key was the region). */
typedef struct {
    char region[PX_REGION_LABEL_MAX]; /* receiving region's label, embedded */
    int  delta;     /* signed ticks: + = down/away, - = up/toward — context */
    int  modifiers; /* PX_MOD_* bitmask — the app reads (Ctrl = zoom),
                     * the compile does not interpret                       */
} px_wheel_intent;

/* Compile a wheel event into (estimate, payload). Scans the
 * registry topmost-first for the first region containing (x, y)
 * whose AFFORDS edges include a live estimate target; on a hit,
 * fills *out (embedded label + ticks + modifiers) and returns
 * the LAST-declared estimate target (the same
 * last-declared-first rule as the closure form — pinned by
 * tests/test_wheel.c). Returns NULL (and zeroes *out) when the
 * cursor is over no estimate-receiving region — the caller
 * then falls back to the raw on_wheel callback. Window-free and
 * backend-free by design: a pure function of (registry, graph,
 * x, y, dy, modifiers), testable without a display. */
px_estimate* px_afford_compile_wheel(px_graph* g, double x, double y,
                                     int wheel_dy, int modifiers,
                                     px_wheel_intent* out);

/* Does this region afford wheel adjustment (an AFFORDS edge to
 * a live estimate) in `g`? The pure graph query behind the wheel
 * compile, the a11y projection (PX_A11Y_STATE_SCROLLABLE), and
 * the hint renderer's third color — the estimate-form sibling
 * of px_region_affords_process / px_region_affords_closure. A
 * freed estimate target answers false (the live-registry
 * predicate px_is_estimate, never a type pun on the void*
 * node). */
bool px_region_affords_estimate(px_graph* g, const px_region* r);

/* Registry iteration, newest-first — the z-order scan order, read
 * forward. The honest registry projection for presentation-side
 * readers that enumerate ALL regions (not just the focusable
 * ones): px_afford_draw_hints (fb.h) is the first consumer. The
 * focus ring is the SAME registry read backward in creation
 * order — one registry, three honest projections (z-order, focus
 * order, enumeration).
 *
 *   px_region_first()          — newest-declared region, NULL if
 *                               the registry is empty
 *   px_region_next(r)          — the region declared just before
 *                               r, NULL after the oldest; a freed
 *                               or unknown r is treated as nowhere
 *                               (returns the head, like the focus
 *                               walk's nowhere rule)
 *
 * Pure queries over the registry — window-free by design. */
px_region* px_region_first(void);
px_region* px_region_next(const px_region* r);

/* Find a live region by exact label — the setup-time half of
 * the label defense (ADR-0017's known issue: label typos fail
 * silently at runtime). Resolve labels ONCE at startup: a NULL
 * return is a VISIBLE failure at init, not a silent miss at
 * click time. The compile-time half is the label constant table
 * (a how-to convention, ADR-0033): the declaration and the
 * comparison share one macro, so a typo cannot compile, and
 * this query catches the remaining case — a typo'd macro
 * against the declaration — loudly at setup. Newest-declared
 * wins on duplicate labels (the z-order rule). Pure registry
 * query: pointer walk, no graph, no allocation. */
px_region* px_region_find_by_label(const char* label);

/* Kind predicates over void* graph nodes — registry-backed
 * (pointer identity against the live interaction / closure /
 * estimate registries), so they never dereference the node and
 * never type-pun. False for NULL, freed objects, regions,
 * estimates, graphs, and anything else that is not the asked
 * kind. px_is_estimate joins the set in v0.9: the wheel form
 * classifies its AFFORDS targets exactly the way the closure
 * and process forms already classified theirs. */
bool px_is_interaction(const void* node);
bool px_is_closure(const void* node);
bool px_is_estimate(const void* node);

/* ============================================================
 * v0.9 (Line 2) — the batch afford-forms scan (ADR-0032)
 *
 * The per-region affordance queries (px_region_affords_process
 * / _closure / _estimate) each run px_query, and every px_query
 * walks the WHOLE edge list twice (count, then fill). A frame
 * that classifies every region — the hint renderer — ran one to
 * three queries per region: O(regions x edges) edge visits per
 * frame. V1 measured the thousand-region case at 7.7 ms, half
 * the 16 ms budget (ADR-0030's own O(regions) prediction, now
 * with numbers).
 *
 * The scan walks the edge list ONCE, aggregates each endpoint's
 * classified forms in a small open-addressing table, and then
 * reports each live region once with the OR of its forms — in
 * REGISTRY order (newest first), the same order the per-region
 * loop produced, so hint pixels are byte-identical (V4's
 * projection determinism holds). One walk: O(regions + edges)
 * total, replacing O(regions x edges).
 * ============================================================ */

typedef enum {
    PX_AFFORD_FORM_NONE     = 0,
    PX_AFFORD_FORM_CLOSURE  = 1 << 0, /* region affords discrete acts    */
    PX_AFFORD_FORM_PROCESS  = 1 << 1, /* region affords drag processes   */
    PX_AFFORD_FORM_ESTIMATE = 1 << 2  /* region affords wheel adjustment */
} px_afford_form;

/* Report callback: one call per region with at least one
 * classified AFFORDS target, `forms` = the OR of that region's
 * forms. Report order is REGISTRY order (newest first). */
typedef void (*px_afford_report_fn)(px_region* region, unsigned forms,
                                    void* user);

/* Report every afforded region once, forms OR-ed, registry
 * order. Returns the number of reports (>= 0), or -1 on
 * allocation failure. Aggregation matches the per-region
 * queries exactly — including px_query's bidirectional matching
 * (an edge names its region endpoint in either position) —
 * pinned by tests/test_forms_scan.c against the per-region
 * path on randomized graphs. Pure function of (registry,
 * graph): no hidden state survives the call. */
int px_afford_forms_scan(px_graph* g, px_afford_report_fn report,
                         void* user);

#ifdef __cplusplus
}
#endif

#endif /* PLANEX_H */
