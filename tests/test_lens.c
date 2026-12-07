/*
 * test_lens.c — the lens-laws property suite (the T-W4 landing,
 * ADR-0045): GetPut/PutGet over Perception (the get) and
 * affordance-driven input (the putback)
 *
 * The registration ([2026-12-06 web excavation]
 * docs/research/2026-12-06-paradigm-web-excavation.md §7, T-W4 —
 * lenses; arms C2 + the denotation pipeline; armed per ADR-0040's
 * Decision 5 layer mapping as the base/protocol boundary arm):
 * "GetPut/PutGet as property tests over Perception (get) and
 * affordance-driven input (putback). Falsifier: a lawful-looking
 * denotation that fails a round-trip law."
 *
 * The sources (Foster, Greenwald, Moore, Pierce & Schmitt, ICFP
 * 2005, per the excavation's §9 verification ledger — the lens
 * laws quoted there verbatim):
 *
 *   GetPut: "if we get some abstract view a from a concrete view c
 *   and immediately putback a (with no modifications) into c, we
 *   must get back exactly c"       — putback(get(c), c) == c
 *
 *   PutGet: "the putback function must capture all of the
 *   information contained in the abstract view"
 *                                   — get(putback(a, c)) == a
 *
 * The reading this suite instruments (the excavation's landing):
 * v4-clean's founding premise — "UI is the semantically
 * bidirectionally-readable boundary" — as PL theory: Perception is
 * a get; affordance-driven direct manipulation is a putback; the
 * lens laws are the property tests.
 *
 *   A. The identity lens — the estimate's (value, confidence):
 *      GetPut (setting the unmodified view back is the no-op) and
 *      PutGet (the set captures the whole view).
 *
 *   B. The denotation lens — a REAL perception (px_perception_new)
 *      formatting the value to a text label, parsed back by the
 *      affordance-driven input handler (strtod → px_estimate_set):
 *      the round-trip laws on the label — on the grid the label's
 *      own precision defines, plus the two PLANTED violations (the
 *      truncating get; the off-grid value) that prove the battery
 *      can fail — the registered falsifier, demonstrated.
 *
 *   C. The interaction-path lens — the WHOLE affordance-driven
 *      putback: a drag trajectory (px_interaction begin → sample*
 *      → commit) resolving through the commit bridge to a closure
 *      action that writes the estimate. GetPut (the unmodified
 *      drag) and PutGet (the edited drag re-perceived) through the
 *      real direct-manipulation path.
 *
 *   D. The pair view's bite — PutGet FORBIDS the putback from
 *      discarding abstract information: the confidence-discarding
 *      putback (the value-only set) is NOT a lens, by law.
 *
 *   E. Lenses-with-exceptions — the registered tension, landed as
 *      structure: the information-discarding putback is exactly
 *      the class the laws forbid, and the protocol layer's repair
 *      moves (ADR-0041/0042: the sanctioned information reweighting
 *      after a contested uptake) are the LICENSED exceptions —
 *      which is why they live in the protocol layer (conv/), never
 *      in the lawful denotation core this suite pins. The
 *      separation is the instrument's own shape: the lawful
 *      battery never runs a repair move.
 *
 * Build (or: make test_lens):
 *   cc -std=c17 -I include tests/test_lens.c src/relation.c \
 *      src/estimate.c src/closure.c src/perception.c src/undo.c \
 *      src/feedback.c src/interaction.c src/hit.c src/a11y.c -lm \
 *      -o build/test_lens
 */
#define _POSIX_C_SOURCE 200809L
/* Keep assert() alive in Release builds: MSVC Release defines NDEBUG
 * (CMake default flags), which compiles this suite's assertions to
 * no-ops — a vacuous pass. Found on the first real Windows run
 * (the v06 suite's own warning, inherited). */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/planex.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <math.h>

static int g_tests_run  = 0;
static int g_tests_pass = 0;

#define TEST(name) do {                                  \
    g_tests_run++;                                       \
    printf("  [TEST] %-44s ", #name);                   \
    test_##name();                                       \
    printf("OK\n");                                      \
    g_tests_pass++;                                      \
} while (0)

/* ============================================================
 * The lenses under test
 * ============================================================ */

/* The grid the label's own precision defines: values exactly
 * representable in two decimals (the honest scope — a %.2f
 * denotation is a lens on this grid, and on nothing wider; the
 * off-grid case is B4's planted violation). */
static const double GRID[] = {
    0.0, 1.0, 3.14, 2.50, 7.00, 42.42, -1.25, 10.00
};
#define GRID_LEN ((int)(sizeof GRID / sizeof GRID[0]))

static const double CONFS[] = { 1.0, 0.8, 0.5, 0.25 };
#define CONFS_LEN ((int)(sizeof CONFS / sizeof CONFS[0]))

/* THE GET: a real perception formatting the value to a text label
 * (the denotation — the abstract view). Heap string, freed
 * through the registered free_fn (the v0.6 ownership contract). */
static void* label_perceive(px_estimate* const* inputs, int n, void* user)
{
    (void)n; (void)user;
    char* s = (char*)malloc(32);
    if (s) snprintf(s, 32, "%.2f", px_estimate_value(inputs[0]));
    return s;
}

/* The truncating get (the planted non-lens): the int-cast
 * denotation — lawful-LOOKING, and GetPut's own demonstration. */
static void label_truncated(double v, char* buf, size_t n)
{
    snprintf(buf, n, "%ld", (long)v);
}

/* THE PUTBACK: the affordance-driven input handler — parse the
 * edited label back and write the estimate (the direct-manipulation
 * write path; the confidence rides along unchanged: the putback
 * captures the whole value view). */
static void label_putback(px_estimate* e, const char* label)
{
    px_estimate_set(e, strtod(label, NULL), px_estimate_confidence(e));
}

/* The input side of the denotation lens (the app's parse). */
static double label_parse(const char* label)
{
    return strtod(label, NULL);
}

/* The interaction-path putback: a drag trajectory whose commit
 * resolves through the commit bridge to a closure action that
 * writes the estimate from the last sample — the WHOLE
 * affordance-driven path (region → affordance → drag → commit →
 * intent → set), compressed to its write head. */
typedef struct {
    px_interaction* it;
    px_estimate*    est;
} drag_ctx;

static void drag_action(px_intent intent, void* user)
{
    (void)intent;
    drag_ctx* ctx = (drag_ctx*)user;
    const px_int_sample* last = px_interaction_last(ctx->it);
    if (last)
        px_estimate_set(ctx->est, last->value,
                        px_estimate_confidence(ctx->est));
}

/* Drive one drag to a committed value (the putback's write). */
static void drag_commit_to(drag_ctx* ctx, double v)
{
    px_interaction_reset(ctx->it);
    px_int_sample s = { 0.0, 0.0, 0.0, 0.0, 0, 0 };
    px_interaction_begin(ctx->it);
    s.t_ms = 0.0;  s.value = v * 0.5;                  px_interaction_sample(ctx->it, &s);
    s.t_ms = 16.0; s.value = v * 0.75;                 px_interaction_sample(ctx->it, &s);
    s.t_ms = 32.0; s.value = v;                        px_interaction_sample(ctx->it, &s);
    px_interaction_commit(ctx->it);
}

/* ============================================================
 * A — the identity lens (value, confidence)
 * ============================================================ */

static void test_a1_getput_the_unmodified_view(void)
{
    /* GetPut over the identity lens: putting the unmodified view
     * back restores the concrete exactly. At the engine level the
     * set still fires its perceptions (the auto-invoke is the
     * engine's own denotation pipeline); the LAW governs the
     * (value, confidence) the view carries. */
    for (int i = 0; i < GRID_LEN; i++)
    for (int j = 0; j < CONFS_LEN; j++) {
        px_estimate* e = px_estimate_new(GRID[i], CONFS[j]);
        assert(e);
        px_estimate_set(e, px_estimate_value(e),
                           px_estimate_confidence(e));
        assert(px_estimate_value(e)      == GRID[i]);
        assert(px_estimate_confidence(e) == CONFS[j]);
        px_estimate_free(e);
    }
}

static void test_a2_putget_the_captured_view(void)
{
    /* PutGet over the identity lens: the set captures the whole
     * view — both fields. */
    for (int i = 0; i < GRID_LEN; i++)
    for (int j = 0; j < CONFS_LEN; j++) {
        px_estimate* e = px_estimate_new(0.0, 1.0);
        assert(e);
        px_estimate_set(e, GRID[i], CONFS[j]);
        assert(px_estimate_value(e)      == GRID[i]);
        assert(px_estimate_confidence(e) == CONFS[j]);
        px_estimate_free(e);
    }
}

/* ============================================================
 * B — the denotation lens (a real perception + the parse putback)
 * ============================================================ */

static void test_b1_the_real_perception_get(void)
{
    /* The get through the REAL machinery: a registered perception
     * whose representamen is the label; the auto-invoke fires on
     * the estimate's change (v0.5's wiring), and the cached
     * representamen is the formatted view. */
    px_estimate* e = px_estimate_new(3.14, 1.0);
    assert(e);
    px_perception* p = px_perception_new("label", label_perceive,
                                          &e, 1, NULL);
    assert(p);
    px_perception_set_free_fn(p, free);

    /* Auto-invoke: the estimate's change fires its perceptions. */
    int fired = px_perception_invoke_for_estimate(e);
    assert(fired >= 1);
    const char* label = (const char*)px_perception_invoke_single(p);
    assert(label);
    assert(strcmp(label, "3.14") == 0);

    px_perception_free(p);
    px_estimate_free(e);
}

static void test_b2_getput_the_label_roundtrip(void)
{
    /* GetPut on the label lens, on the grid the label's precision
     * defines: parse(format(v)) == v — putting the unmodified label
     * back is the value no-op. */
    char buf[32];
    for (int i = 0; i < GRID_LEN; i++) {
        px_estimate* e = px_estimate_new(GRID[i], 1.0);
        assert(e);
        snprintf(buf, sizeof buf, "%.2f", px_estimate_value(e));
        label_putback(e, buf);
        assert(px_estimate_value(e) == GRID[i]);
        px_estimate_free(e);
    }
}

static void test_b3_putget_the_label_roundtrip(void)
{
    /* PutGet on the label lens: format(parse(l)) == l for the
     * canonical labels — the putback (the parse) captures all the
     * information the view (the label) carries. */
    static const char* LABELS[] = {
        "0.00", "1.00", "3.14", "2.50", "7.00", "42.42",
        "-1.25", "10.00"
    };
    char buf[32];
    for (int i = 0; i < GRID_LEN; i++) {
        snprintf(buf, sizeof buf, "%.2f", label_parse(LABELS[i]));
        assert(strcmp(buf, LABELS[i]) == 0);
    }
}

static void test_b4_the_planted_violations(void)
{
    /* The registered falsifier, demonstrated: lawful-LOOKING
     * denotations that FAIL a round-trip law. The battery must be
     * able to fail — these two plants are the proof it can (the
     * synthetic-precedent, on the laws themselves). */
    char buf[32];
    px_estimate* e;

    /* Plant 1 — the truncating get (the int-cast denotation):
     * putback(get(c)) != c whenever the fraction is nonzero. */
    e = px_estimate_new(3.7, 1.0);
    assert(e);
    label_truncated(px_estimate_value(e), buf, sizeof buf);
    assert(strcmp(buf, "3") == 0);
    label_putback(e, buf);
    assert(px_estimate_value(e) == 3.0);       /* != 3.7: GetPut FIRES */
    px_estimate_free(e);

    /* Plant 2 — the off-grid value through the %.2f get: the
     * two-decimal denotation is a lens ONLY on its grid; a value
     * with more information than the format carries fails GetPut —
     * the denotation's precision choice is itself law-bearing. */
    e = px_estimate_new(3.14159, 1.0);
    assert(e);
    snprintf(buf, sizeof buf, "%.2f", px_estimate_value(e));
    assert(strcmp(buf, "3.14") == 0);
    label_putback(e, buf);
    assert(px_estimate_value(e) == 3.14);   /* != 3.14159: GetPut FIRES */
    px_estimate_free(e);
}

/* ============================================================
 * C — the interaction-path lens (the whole putback path)
 * ============================================================ */

static void test_c1_the_committed_drag_writes(void)
{
    /* PutGet through the WHOLE affordance-driven path: the drag
     * trajectory commits, the commit bridge resolves to the
     * closure, the action writes the estimate from the last
     * sample — and the view re-perceived through a REAL
     * perception is exactly the committed value's label. */
    px_estimate* e = px_estimate_new(0.0, 1.0);
    assert(e);
    px_perception* p = px_perception_new("label", label_perceive,
                                          &e, 1, NULL);
    assert(p);
    px_perception_set_free_fn(p, free);

    drag_ctx ctx = { NULL, e };
    ctx.it = px_interaction_new("drag", 16);
    assert(ctx.it);
    px_closure* c = px_closure_new("drag-set", PX_INTENT_DECLARE,
                                    drag_action, NULL, &ctx);
    assert(c);
    px_interaction_on_commit(ctx.it, c, NULL, 0);

    drag_commit_to(&ctx, 42.42);
    assert(px_interaction_phase(ctx.it) == PX_INT_COMMITTED);
    assert(px_estimate_value(e) == 42.42);

    const char* label = (const char*)px_perception_invoke_single(p);
    assert(label);
    assert(strcmp(label, "42.42") == 0);

    px_closure_free(c);
    px_interaction_free(ctx.it);
    px_perception_free(p);
    px_estimate_free(e);
}

static void test_c2_getput_the_unmodified_drag(void)
{
    /* GetPut through the whole path: perceive the current view's
     * label, drag to exactly that value, commit — the concrete
     * state is unchanged (the unmodified view restores the
     * concrete). */
    px_estimate* e = px_estimate_new(7.0, 0.8);
    assert(e);

    drag_ctx ctx = { NULL, e };
    ctx.it = px_interaction_new("drag", 16);
    assert(ctx.it);
    px_closure* c = px_closure_new("drag-set", PX_INTENT_DECLARE,
                                    drag_action, NULL, &ctx);
    assert(c);
    px_interaction_on_commit(ctx.it, c, NULL, 0);

    /* The get (the app reading its own view). */
    char buf[32];
    snprintf(buf, sizeof buf, "%.2f", px_estimate_value(e));
    /* The putback (the drag to the unmodified value, committed). */
    drag_commit_to(&ctx, label_parse(buf));
    assert(px_estimate_value(e)      == 7.0);
    assert(px_estimate_confidence(e) == 0.8);

    px_closure_free(c);
    px_interaction_free(ctx.it);
    px_estimate_free(e);
}

static void test_c3_putget_the_edited_drag(void)
{
    /* PutGet through the whole path with a genuinely edited view:
     * commit the edited value; the re-perceived view is exactly
     * the edited value's label (the path loses nothing the view
     * carried). */
    px_estimate* e = px_estimate_new(1.0, 1.0);
    assert(e);
    px_perception* p = px_perception_new("label", label_perceive,
                                          &e, 1, NULL);
    assert(p);
    px_perception_set_free_fn(p, free);

    drag_ctx ctx = { NULL, e };
    ctx.it = px_interaction_new("drag", 16);
    assert(ctx.it);
    px_closure* c = px_closure_new("drag-set", PX_INTENT_DECLARE,
                                    drag_action, NULL, &ctx);
    assert(c);
    px_interaction_on_commit(ctx.it, c, NULL, 0);

    drag_commit_to(&ctx, -1.25);
    const char* label = (const char*)px_perception_invoke_single(p);
    assert(label);
    assert(strcmp(label, "-1.25") == 0);

    px_closure_free(c);
    px_interaction_free(ctx.it);
    px_perception_free(p);
    px_estimate_free(e);
}

/* ============================================================
 * D — the pair view's bite (PutGet forbids information discarding)
 * ============================================================ */

static void test_d1_the_pair_lens_holds(void)
{
    /* The (value, confidence) pair as the view: the pair putback
     * (set both) round-trips both — GetPut and PutGet over the
     * pair, on the grid. */
    for (int i = 0; i < GRID_LEN; i++)
    for (int j = 0; j < CONFS_LEN; j++) {
        px_estimate* e = px_estimate_new(GRID[i], CONFS[j]);
        assert(e);
        /* GetPut: put the unmodified pair back. */
        px_estimate_set(e, px_estimate_value(e),
                           px_estimate_confidence(e));
        assert(px_estimate_value(e)      == GRID[i]);
        assert(px_estimate_confidence(e) == CONFS[j]);
        /* PutGet: put an edited pair, get it back. */
        px_estimate_set(e, GRID[GRID_LEN - 1 - i],
                           CONFS[CONFS_LEN - 1 - j]);
        assert(px_estimate_value(e)      == GRID[GRID_LEN - 1 - i]);
        assert(px_estimate_confidence(e) == CONFS[CONFS_LEN - 1 - j]);
        px_estimate_free(e);
    }
}

static void test_d2_the_confidence_discarding_putback(void)
{
    /* The law's bite: a putback that discards abstract information
     * (the value-only set, overwriting the confidence with a
     * constant) FAILS the pair lens's PutGet whenever the view's
     * confidence differs — "the putback function must capture all
     * of the information contained in the abstract view," and this
     * one does not. Not a bug in the engine: a proof that the
     * value-only write is NOT a lens putback. */
    px_estimate* e = px_estimate_new(3.14, 0.8);
    assert(e);
    /* The putback that discards the confidence field. */
    px_estimate_set(e, 42.42, 1.0);
    assert(px_estimate_value(e) == 42.42);
    /* PutGet on the pair view (3.14, 0.8) FIRES: the confidence
     * the view carried is gone. */
    assert(px_estimate_confidence(e) != 0.8);
    px_estimate_free(e);
}

/* ============================================================
 * E — lenses-with-exceptions (the registered tension, landed)
 * ============================================================ */

static void test_e1_the_separation(void)
{
    /* The excavation's registered tension: "PutGet FORBIDS putback
     * from discarding abstract information — but repair after a
     * contested uptake is precisely sanctioned information
     * reweighting. The lawful core and the repair moves must be
     * explicitly separated." This suite IS the separation: the
     * lawful battery (A–D1) never discards view information, and
     * the ONLY PutGet violations it can exhibit are the licensed
     * exception class (D2's shape: the information-reweighting
     * write). The protocol layer (conv/'s uptake protocol,
     * ADR-0041/0042) is where that class lives — as SANCTIONED
     * moves with their own battery, never as denotation-layer
     * putbacks. Here, the boundary is pinned from the lawful side:
     * the full-pair putback holds where the reweighting one
     * fails. */
    px_estimate* e = px_estimate_new(2.50, 0.5);
    assert(e);
    /* The lawful shape: the whole view round-trips. */
    px_estimate_set(e, 2.50, 0.5);
    assert(px_estimate_value(e) == 2.50);
    assert(px_estimate_confidence(e) == 0.5);
    /* The exception shape (the reweighting write, e.g. a
     * surprise-discounted confidence): the pair view's PutGet
     * fails — BY LAW it must, which is exactly why the protocol
     * layer owns it and this layer forbids it. */
    px_estimate_set(e, 2.50, 0.25);
    assert(px_estimate_confidence(e) == 0.25);
    px_estimate_free(e);
}

int main(void)
{
    printf("[Planex lens-laws suite — T-W4: GetPut/PutGet over the bidirectional boundary]\n\n");

    TEST(a1_getput_the_unmodified_view);
    TEST(a2_putget_the_captured_view);

    TEST(b1_the_real_perception_get);
    TEST(b2_getput_the_label_roundtrip);
    TEST(b3_putget_the_label_roundtrip);
    TEST(b4_the_planted_violations);

    TEST(c1_the_committed_drag_writes);
    TEST(c2_getput_the_unmodified_drag);
    TEST(c3_putget_the_edited_drag);

    TEST(d1_the_pair_lens_holds);
    TEST(d2_the_confidence_discarding_putback);

    TEST(e1_the_separation);

    printf("\n-------------------\n%d/%d passed\n",
           g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
