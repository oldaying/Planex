/*
 * test_afford_hints.c — affordance visual hints (ADR-0030), the
 * presentation half of the affordance query
 *
 * ui-essence-layers.md's audit line said the query half is
 * canonical while rendering "does not yet visually differentiate
 * available affordances to the user". This suite verifies the
 * close:
 *
 *   H1 — derivation: a region affording a closure gets the
 *        closure-hint outline on its rect border — the hint comes
 *        from the AFFORDS edge, and from nowhere else
 *
 *   H2 — negative: a region with NO affordance edges gets no hint
 *        pixels at all (a label, not a control)
 *
 *   H3 — the process form: a region affording a px_interaction
 *        gets the process-hint color (drag-ability is visible)
 *
 *   H4 — the dual-form rule as the compile reads it: a region
 *        affording BOTH forms shows the PROCESS hint (a press will
 *        begin the process — the hint must show what will happen)
 *
 *   H5 — default style: NULL style == PX_ACCENT / PX_SUCCESS
 *
 *   H6 — the return count is the number of hinted regions
 *
 *   H7 — purity: the same (registry, graph, fb) renders
 *        byte-identical frames — twice, and after a clear + redraw
 *
 *   H8 — registry enumeration: px_region_first/px_region_next walk
 *        ALL regions newest-first (the z-order scan order, forward)
 *
 *   H9 — NULL safety: NULL graph or NULL framebuffer draws nothing
 *
 *   H10 — the closure-form query siblings: px_region_affords_
 *         closure is the exact mirror of px_region_affords_process
 *
 * Build (or: make test_afford_hints):
 *   cc -std=c17 -I include tests/test_afford_hints.c \
 *      src/relation.c src/estimate.c src/closure.c src/hit.c \
 *      src/interaction.c src/undo.c src/perception.c src/feedback.c \
 *      src/fb.c src/font.c -lm -o build/test_afford_hints
 */
#define _POSIX_C_SOURCE 200809L
/* Keep assert() alive in Release builds: MSVC Release defines NDEBUG
 * (CMake default flags), which compiles this suite's assertions to
 * no-ops — a vacuous pass. Found on the first real Windows run
 * (C4700 on the out-param copy was the tell). */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/planex.h"
#include "planex/fb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static int g_tests_run  = 0;
static int g_tests_pass = 0;

#define TEST(name) do {                                  \
    g_tests_run++;                                       \
    printf("  [TEST] %-48s ", #name);                    \
    test_##name();                                       \
    printf("OK\n");                                      \
    g_tests_pass++;                                      \
} while (0)

/* ============================================================
 * Shared helpers
 * ============================================================ */

static bool eval_true(void* u) { (void)u; return true; }

static void on_noop(px_intent i, void* u) { (void)i; (void)u; }

static void drag_phase_noop(px_interaction* it, px_int_phase phase, void* u) {
    (void)it; (void)phase; (void)u;
}

/* The fixture: four regions over an 80x60 framebuffer.
 *
 *   button  (0,0,20,10)   — affords a closure       -> closure hint
 *   slider  (0,20,20,10)  — affords a process only  -> process hint
 *   chip    (40,0,20,10)  — affords BOTH            -> process hint
 *   label   (40,20,20,10) — affords nothing         -> no hint
 *
 * Creation order: button > slider > chip > label, so the registry
 * head (newest) is `label`. */
typedef struct {
    px_graph*        g;
    px_region*       button;
    px_region*       slider;
    px_region*       chip;
    px_region*       label;
    px_closure*      click;
    px_interaction*  drag;
} Hint4;

static void hint4_new(Hint4* f) {
    memset(f, 0, sizeof(*f));
    f->g = px_graph_new();

    f->button = px_region_new((px_rect){ 0, 0, 20, 10 },  "button");
    f->slider = px_region_new((px_rect){ 0, 20, 20, 10 }, "brightness");
    f->chip   = px_region_new((px_rect){ 40, 0, 20, 10 }, "chip");
    f->label  = px_region_new((px_rect){ 40, 20, 20, 10 }, "note");

    f->click = px_closure_new_with_graph(
        "click", PX_INTENT_REQUEST, on_noop, eval_true, NULL, f->g);
    f->drag  = px_interaction_new("drag", 32);
    px_interaction_on_phase(f->drag, drag_phase_noop, NULL);

    px_declare(f->g, f->button, PX_REL_AFFORDS, f->click);
    px_declare(f->g, f->slider, PX_REL_AFFORDS, f->drag);
    px_declare(f->g, f->chip,   PX_REL_AFFORDS, f->click);  /* closure first */
    px_declare(f->g, f->chip,   PX_REL_AFFORDS, f->drag);   /* then process  */
}

static void hint4_free(Hint4* f) {
    px_region_free(f->button);
    px_region_free(f->slider);
    px_region_free(f->chip);
    px_region_free(f->label);
    px_interaction_free(f->drag);
    px_closure_free(f->click);
    px_graph_free(f->g);
}

/* A fresh 80x60 framebuffer cleared to PX_BG. */
static px_fb* fresh_fb(void) {
    px_fb* fb = px_fb_new(80, 60);
    assert(fb);
    px_fb_clear(fb, PX_BG);
    return fb;
}

/* Count DISTINCT pixels of exactly `rgba` on a region's 1px outline
 * (corners counted once — the perimeter pixel count is
 * 2*w + 2*(h-2) = 2*(w+h) - 4). */
static int outline_pixels(px_fb* fb, px_rect rc, uint32_t rgba) {
    int x = (int)rc.x, y = (int)rc.y, w = (int)rc.w, h = (int)rc.h;
    int n = 0;
    for (int i = 0; i < w; i++) {
        if (px_fb_get_pixel(fb, x + i, y)         == rgba) n++;
        if (px_fb_get_pixel(fb, x + i, y + h - 1) == rgba) n++;
    }
    for (int j = 1; j < h - 1; j++) {
        if (px_fb_get_pixel(fb, x,         y + j) == rgba) n++;
        if (px_fb_get_pixel(fb, x + w - 1, y + j) == rgba) n++;
    }
    return n;
}

/* ============================================================
 * H1 — derivation: closure affordance -> closure-hint outline
 * ============================================================ */

static void test_h1_closure_region_gets_closure_hint(void) {
    Hint4 f;
    hint4_new(&f);
    px_fb* fb = fresh_fb();

    px_afford_hint_style style = { 0xFF00FF00, 0xFF0000FF, 0 };  /* magenta / blue; wheel zeroed — the same implicit value, stated so -Wmissing-field-initializers is honest */
    int hinted = px_afford_draw_hints(f.g, fb, &style);
    assert(hinted == 3);  /* button + slider + chip; label affords nothing */

    /* The button's outline is exactly the closure hint color, and
     * the interior is untouched — the hint is the border, derived
     * from the AFFORDS edge. */
    assert(outline_pixels(fb, px_region_rect(f.button), 0xFF00FF00)
           == 2 * (20 + 10) - 4);   /* full perimeter, 1px */
    assert(px_fb_get_pixel(fb, 10, 5) == PX_BG);  /* interior */

    px_fb_free(fb);
    hint4_free(&f);
}

/* ============================================================
 * H2 — negative: no affordance edges -> no hint pixels at all
 * ============================================================ */

static void test_h2_unaffording_region_gets_no_hint(void) {
    Hint4 f;
    hint4_new(&f);
    px_fb* fb = fresh_fb();

    px_afford_hint_style style = { 0xFF00FF00, 0xFF0000FF, 0 }; /* magenta / blue; wheel zeroed — same implicit value, stated so -Wmissing-field-initializers is honest */
    px_afford_draw_hints(f.g, fb, &style);

    /* The label's border AND interior stay background. */
    assert(outline_pixels(fb, px_region_rect(f.label), 0xFF00FF00) == 0);
    assert(outline_pixels(fb, px_region_rect(f.label), 0xFF0000FF) == 0);
    assert(px_fb_get_pixel(fb, 50, 25) == PX_BG);

    px_fb_free(fb);
    hint4_free(&f);
}

/* ============================================================
 * H3 — the process form: drag-ability is visible
 * ============================================================ */

static void test_h3_process_region_gets_process_hint(void) {
    Hint4 f;
    hint4_new(&f);
    px_fb* fb = fresh_fb();

    px_afford_hint_style style = { 0xFF00FF00, 0xFF0000FF, 0 }; /* magenta / blue; wheel zeroed — same implicit value, stated so -Wmissing-field-initializers is honest */
    px_afford_draw_hints(f.g, fb, &style);

    /* The slider affords ONLY a process: blue outline, no magenta. */
    assert(outline_pixels(fb, px_region_rect(f.slider), 0xFF0000FF)
           == 2 * (20 + 10) - 4);
    assert(outline_pixels(fb, px_region_rect(f.slider), 0xFF00FF00) == 0);

    px_fb_free(fb);
    hint4_free(&f);
}

/* ============================================================
 * H4 — dual form: the process hint wins (as the compile rules)
 * ============================================================ */

static void test_h4_dual_form_region_shows_process_hint(void) {
    Hint4 f;
    hint4_new(&f);
    px_fb* fb = fresh_fb();

    px_afford_hint_style style = { 0xFF00FF00, 0xFF0000FF, 0 }; /* magenta / blue; wheel zeroed — same implicit value, stated so -Wmissing-field-initializers is honest */
    px_afford_draw_hints(f.g, fb, &style);

    /* The chip affords BOTH, but a press compiles to the process
     * (ADR-0021's dual-form rule) — so the hint shows the process
     * color, exactly what a press on the chip will begin. */
    assert(outline_pixels(fb, px_region_rect(f.chip), 0xFF0000FF)
           == 2 * (20 + 10) - 4);
    assert(outline_pixels(fb, px_region_rect(f.chip), 0xFF00FF00) == 0);

    px_fb_free(fb);
    hint4_free(&f);
}

/* ============================================================
 * H5 — default style: NULL == PX_ACCENT / PX_SUCCESS
 * ============================================================ */

static void test_h5_default_style_is_accent_success(void) {
    Hint4 f;
    hint4_new(&f);

    px_fb* fb = fresh_fb();
    px_afford_draw_hints(f.g, fb, NULL);
    assert(outline_pixels(fb, px_region_rect(f.button), PX_ACCENT)
           == 2 * (20 + 10) - 4);
    assert(outline_pixels(fb, px_region_rect(f.slider), PX_SUCCESS)
           == 2 * (20 + 10) - 4);
    px_fb_free(fb);

    px_fb* fb2 = fresh_fb();
    px_afford_hint_style defaults = { PX_ACCENT, PX_SUCCESS, PX_WARNING };  /* wheel stated — same implicit value, -Wmissing-field-initializers honest */
    px_afford_draw_hints(f.g, fb2, &defaults);
    assert(outline_pixels(fb2, px_region_rect(f.button), PX_ACCENT)
           == 2 * (20 + 10) - 4);
    px_fb_free(fb2);

    hint4_free(&f);
}

/* ============================================================
 * H6 — the return count is the hinted-region count
 * ============================================================ */

static void test_h6_return_count_counts_hinted_regions(void) {
    Hint4 f;
    hint4_new(&f);
    px_fb* fb = fresh_fb();

    assert(px_afford_draw_hints(f.g, fb, NULL) == 3);

    /* Kill one affordance edge: the count drops by exactly one —
     * the hint follows the graph, not a cached list. */
    px_undeclare(f.g, f.button, PX_REL_AFFORDS, f.click);
    assert(px_afford_draw_hints(f.g, fb, NULL) == 2);

    /* Kill the remaining edges: nothing left to hint. */
    px_undeclare(f.g, f.slider, PX_REL_AFFORDS, f.drag);
    px_undeclare(f.g, f.chip,   PX_REL_AFFORDS, f.click);
    px_undeclare(f.g, f.chip,   PX_REL_AFFORDS, f.drag);
    assert(px_afford_draw_hints(f.g, fb, NULL) == 0);

    px_fb_free(fb);
    hint4_free(&f);
}

/* ============================================================
 * H7 — purity: identical inputs render byte-identical frames
 * ============================================================ */

static void test_h7_pure_render_is_deterministic(void) {
    Hint4 f;
    hint4_new(&f);

    px_fb* a = fresh_fb();
    px_fb* b = fresh_fb();
    px_afford_draw_hints(f.g, a, NULL);
    px_afford_draw_hints(f.g, b, NULL);

    const uint32_t* pa = px_fb_pixels(a);
    const uint32_t* pb = px_fb_pixels(b);
    assert(memcmp(pa, pb, sizeof(uint32_t) * 80 * 60) == 0);

    /* And after a clear + redraw: the same frame again. */
    px_fb_clear(b, PX_BG);
    px_afford_draw_hints(f.g, b, NULL);
    assert(memcmp(pa, px_fb_pixels(b), sizeof(uint32_t) * 80 * 60) == 0);

    px_fb_free(a);
    px_fb_free(b);
    hint4_free(&f);
}

/* ============================================================
 * H8 — registry enumeration: first/next walk all, newest-first
 * ============================================================ */

static void test_h8_enumeration_is_newest_first_total(void) {
    Hint4 f;
    hint4_new(&f);

    /* Creation order: button > slider > chip > label, so the head
     * (newest) is the label. Enumeration walks newest -> oldest. */
    px_region* order[4];
    int n = 0;
    for (px_region* r = px_region_first(); r; r = px_region_next(r)) {
        assert(n < 4);
        order[n++] = r;
    }
    assert(n == 4);                                   /* total */
    assert(order[0] == f.label);                      /* newest */
    assert(order[1] == f.chip);
    assert(order[2] == f.slider);
    assert(order[3] == f.button);                     /* oldest */

    /* Nowhere rules: NULL and an unknown pointer both resolve to
     * the head, the focus walk's nowhere discipline. (An unknown
     * pointer is safe by construction: px_region_next only
     * compares pointers — it never dereferences `r`.) */
    assert(px_region_first() == px_region_next(NULL));
    assert(px_region_next((const px_region*)f.g) == px_region_first());

    /* Empty registry: first is NULL, next of NULL is NULL. */
    Hint4 tmp;
    hint4_new(&tmp);
    px_region_free(tmp.button);
    px_region_free(tmp.slider);
    px_region_free(tmp.chip);
    px_region_free(tmp.label);
    px_interaction_free(tmp.drag);
    px_closure_free(tmp.click);
    px_graph_free(tmp.g);

    hint4_free(&f);   /* f's regions leave the registry too */

    assert(px_region_first() == NULL);
    assert(px_region_next(NULL) == NULL);

    (void)order;
}

/* ============================================================
 * H9 — NULL safety
 * ============================================================ */

static void test_h9_null_graph_or_fb_draws_nothing(void) {
    Hint4 f;
    hint4_new(&f);
    px_fb* fb = fresh_fb();

    assert(px_afford_draw_hints(NULL, fb, NULL) == 0);
    assert(px_afford_draw_hints(f.g, NULL, NULL) == 0);
    assert(px_afford_draw_hints(NULL, NULL, NULL) == 0);

    /* fb untouched by the NULL-graph call. */
    assert(px_fb_get_pixel(fb, 0, 0) == PX_BG);

    px_fb_free(fb);
    hint4_free(&f);
}

/* ============================================================
 * H10 — the closure-form query mirrors the process-form query
 * ============================================================ */

static void test_h10_affords_closure_mirrors_affords_process(void) {
    Hint4 f;
    hint4_new(&f);

    assert(px_region_affords_closure(f.g, f.button) == true);
    assert(px_region_affords_closure(f.g, f.chip)   == true);
    assert(px_region_affords_closure(f.g, f.slider) == false); /* process only */
    assert(px_region_affords_closure(f.g, f.label)   == false); /* nothing */

    assert(px_region_affords_process(f.g, f.slider) == true);
    assert(px_region_affords_process(f.g, f.chip)   == true);
    assert(px_region_affords_process(f.g, f.button) == false);
    assert(px_region_affords_process(f.g, f.label)  == false);

    /* NULL safety — both forms. */
    assert(px_region_affords_closure(NULL, f.button) == false);
    assert(px_region_affords_closure(f.g, NULL) == false);
    assert(px_region_affords_process(NULL, f.button) == false);
    assert(px_region_affords_process(f.g, NULL) == false);

    hint4_free(&f);
}

/* ============================================================
 * main
 * ============================================================ */

int main(void) {
    printf("test_afford_hints — the presentation half of the afford\n");
    printf("query (ADR-0030)\n");
    printf("================================================================\n");
    printf("Validates: hints derive from AFFORDS edges; dual-form rule\n");
    printf("           precedence; purity; registry enumeration.\n\n");

    TEST(h1_closure_region_gets_closure_hint);
    TEST(h2_unaffording_region_gets_no_hint);
    TEST(h3_process_region_gets_process_hint);
    TEST(h4_dual_form_region_shows_process_hint);
    TEST(h5_default_style_is_accent_success);
    TEST(h6_return_count_counts_hinted_regions);
    TEST(h7_pure_render_is_deterministic);
    TEST(h8_enumeration_is_newest_first_total);
    TEST(h9_null_graph_or_fb_draws_nothing);
    TEST(h10_affords_closure_mirrors_affords_process);

    printf("\n--------------------------------\n");
    printf("%d/%d passed\n", g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
