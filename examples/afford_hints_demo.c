/*
 * afford_hints_demo.c — the presentation half of the affordance
 * query (ADR-0030)
 *
 * The audit line in ui-essence-layers.md said the query half of
 * affordances is canonical while "rendering does not yet visually
 * differentiate available affordances to the user" — the a11y
 * focus ring (ADR-0020) derived affordance data from the AFFORDS
 * graph, but the pixel channel consumed none of it.
 *
 * This demo closes that half. THE SAME GRAPH serves both sides:
 *
 *   - the QUERY side: px_afford_compile* resolve where you act
 *   - the PRESENT side: px_afford_draw_hints outline where you
 *     CAN act — derived, not declared (the app adds no data)
 *
 * The one-sentence claim it grounds: "where can I act?" is now a
 * visible property of the frame, not a screen-reader privilege.
 *
 * Build (or: make build/afford_hints_demo):
 *   cc -std=c17 -I include examples/afford_hints_demo.c \
 *      src/relation.c src/estimate.c src/closure.c src/hit.c \
 *      src/interaction.c src/undo.c src/perception.c src/feedback.c \
 *      src/fb.c src/font.c src/a11y.c src/layout.c src/actor.c \
 *      src/breakdown.c src/app.c src/headless.c -lm -o build/afford_hints_demo
 * ================================================================== */

#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/planex.h"
#include "planex/fb.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>

static bool eval_true(void* u) { (void)u; return true; }

/* ---- the label defense (ADR-0033) — the compile-time half ----
 *
 * ONE constant table: the declarations below and every comparison
 * share these macros, so a typo'd label cannot compile (undeclared
 * identifier). Paired with px_region_find_by_label at setup, the
 * remaining failure mode fails VISIBLY at init. */
#define APP_L_OK         "ok"
#define APP_L_BRIGHTNESS "brightness"
#define APP_L_CHIP       "chip"
#define APP_L_NOTE       "note"

static void on_click(px_intent i, void* u) { (void)i; (void)u; }

static void drag_phase(px_interaction* it, px_int_phase phase, void* u) {
    (void)it; (void)phase; (void)u;
}

int main(void) {
    printf("Planex afford_hints_demo — the presentation half of the afford query (ADR-0030)\n");
    printf("==================================================================================\n");
    printf("Validates: available affordances are VISIBLE, derived from the\n");
    printf("           same AFFORDS edges the compile steps read.\n\n");

    /* The app declares regions + AFFORDS edges — ONE set of data. */
    px_graph* g = px_graph_new();

    px_region* ok    = px_region_new((px_rect){ 2, 2, 16, 5 },  APP_L_OK);
    px_region* slide = px_region_new((px_rect){ 2, 9, 16, 4 },  APP_L_BRIGHTNESS);
    px_region* chip  = px_region_new((px_rect){ 22, 2, 14, 5 }, APP_L_CHIP);
    px_region* title = px_region_new((px_rect){ 22, 9, 14, 4 }, APP_L_NOTE);

    /* The setup-time half: resolve every label ONCE at init — a
     * NULL here names the typo'd label visibly. */
    assert(px_region_find_by_label(APP_L_OK)         == ok);
    assert(px_region_find_by_label(APP_L_BRIGHTNESS) == slide);
    assert(px_region_find_by_label(APP_L_CHIP)       == chip);
    assert(px_region_find_by_label(APP_L_NOTE)        == title);

    px_closure* click = px_closure_new_with_graph(
        "click", PX_INTENT_REQUEST, on_click, eval_true, NULL, g);
    px_interaction* drag = px_interaction_new("drag", 32);
    px_interaction_on_phase(drag, drag_phase, NULL);

    px_declare(g, ok,    PX_REL_AFFORDS, click);  /* discrete act  */
    px_declare(g, slide, PX_REL_AFFORDS, drag);  /* process act   */
    px_declare(g, chip,  PX_REL_AFFORDS, click);  /* dual form...  */
    px_declare(g, chip,  PX_REL_AFFORDS, drag);   /* ...process wins */
    /* title: no AFFORDS edge — a label, not a control */

    /* ============ 1. The query half (already canonical) ============ */
    printf("[1] the query half — compile resolves where you act:\n");
    px_pointer_intent pi;
    px_closure* c = px_afford_compile(g, 5, 4, 1, &pi);
    printf("    click at (5,4)  -> closure %s (region '%s')\n",
           c ? "ok" : "none", c ? pi.region : "-");
    assert(c == click && strcmp(pi.region, APP_L_OK) == 0);

    px_drag_intent di;
    px_interaction* p = px_afford_compile_process(g, 5, 11, 1, &di);
    printf("    press at (5,11) -> process (region '%s')\n", di.region);
    assert(p == drag && strcmp(di.region, APP_L_BRIGHTNESS) == 0);

    px_interaction* p2 = px_afford_compile_process(g, 25, 4, 1, &di);
    printf("    press at (25,4) on the dual-form chip -> process (region '%s')\n",
           di.region);
    assert(p2 == drag && strcmp(di.region, APP_L_CHIP) == 0);
    printf("    press at (25,11) on 'note' -> nothing (no AFFORDS edge)\n");
    assert(px_afford_compile_process(g, 25, 11, 1, &di) == NULL);

    /* ========= 2. The presentation half (this demo's point) ========= */
    printf("\n[2] the presentation half — px_afford_draw_hints derives\n");
    printf("    the SAME edges as visible outlines (no extra data):\n\n");

    px_fb* fb = px_fb_new(40, 16);
    px_fb_clear(fb, PX_BG);
    /* the app draws its own content first (label text, surfaces) */
    px_fb_draw_text(fb, 3, 11, APP_L_NOTE, PX_TEXT_DIM);

    int hinted = px_afford_draw_hints(g, fb, NULL);  /* library default style */
    printf("    hinted regions: %d (ok=closure, slide=process, chip=process;\n"
           "    note gets nothing — it affords nothing)\n\n", hinted);
    assert(hinted == 3);

    px_fb_dump_ascii(fb);

    /* ============ 3. The derivation is graph-driven ============ */
    printf("\n[3] the hints follow the graph, not a cached list:\n");
    px_undeclare(g, slide, PX_REL_AFFORDS, drag);
    printf("    px_undeclare(slide AFFORDS drag) -> hinted regions: %d\n",
           px_afford_draw_hints(g, fb, NULL));
    assert(px_afford_draw_hints(g, fb, NULL) == 2);
    printf("    (the slider stopped being draggable, so it stopped\n"
           "     being hinted — same commit, both sides)\n");

    /* Cleanup */
    px_fb_free(fb);
    px_region_free(ok);
    px_region_free(slide);
    px_region_free(chip);
    px_region_free(title);
    px_interaction_free(drag);
    px_closure_free(click);
    px_graph_free(g);

    printf("\nWhat this proves (ADR-0030):\n");
    printf("  1. Affordance visibility is DERIVED from the AFFORDS graph\n");
    printf("  2. The query half and the presentation half read ONE graph\n");
    printf("  3. Dual-form regions hint what a press will begin (process)\n");
    printf("  4. Unaffording regions are never hinted, by construction\n");
    return 0;
}
