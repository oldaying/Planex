/*
 * test_wheel.c — the wheel form: adjustment intent compilation
 * (ADR-0031) + the label defense (ADR-0033)
 *
 * L16/ADR-0022's census named the wheel "the standing raw-only
 * debt": the one desktop event class with no compile form. The
 * corpus carried the cost (P34/P38 forced on "wheel events land
 * but no scroll abstraction"), and the audit's D2 finding named
 * the mechanism: wheel intents were unserializable, unreplayable,
 * unaudited. This suite verifies the retire:
 *
 *   W1 — basic compile: a wheel over a region affording an
 *        estimate resolves to (target, intent) — embedded label,
 *        ticks and modifiers as payload, never routing keys
 *
 *   W2 — the value contract: the compile product survives region
 *        free (the label is embedded, the intent is a value)
 *
 *   W3 — the z-scan-down: a wheel bubbles DOWN the z-order to the
 *        scrollable container while a press still compiles the
 *        topmost item — the deliberate asymmetry, bubbling as one
 *        registry pass
 *
 *   W4 — miss: a wheel over no estimate-receiving region returns
 *        NULL with *out zeroed — the fallback contract
 *
 *   W5 — last-declared-first: a region affording two estimates
 *        resolves the LAST-declared target — the rule the closure
 *        and process forms already pinned
 *
 *   W6 — lifetime: a freed estimate target is live-filtered
 *        (pointer comparison, no dereference) — the compile keeps
 *        bubbling, never UB
 *
 *   W7 — the pure query: px_region_affords_estimate answers the
 *        estimate-form sibling of affords_process/_closure
 *
 *   W8 — the third projection: the hint renderer outlines an
 *        estimate-only region in the wheel color; process >
 *        closure > wheel precedence on dual/triple forms
 *
 *   W9 — the a11y projection: PX_A11Y_STATE_SCROLLABLE derives
 *        from the same graph query (the DRAGGABLE discipline)
 *
 *   W10 — find_by_label: exact match, newest-wins on duplicates,
 *        NULL on a typo — the setup-time half of the label defense
 *
 *   W11 — the app-level routing decision: the exact decision
 *         px_app_run runs on PX_EV_WHEEL — compile first, the
 *         semantic hook, the raw fallback after
 *
 * Build (or: make test_wheel):
 *   cc -std=c17 -I include tests/test_wheel.c \
 *      src/relation.c src/estimate.c src/closure.c src/undo.c \
 *      src/perception.c src/feedback.c src/hit.c src/fb.c \
 *      src/font.c src/a11y.c -lm -o build/test_wheel
 */
#define _POSIX_C_SOURCE 200809L
/* Keep assert() alive in Release builds (the test_redo precedent). */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/planex.h"
#include "planex/fb.h"
#include "planex/a11y.h"
#include "planex/app.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static int g_tests_run  = 0;
static int g_tests_pass = 0;

#define TEST(name) do {                                  \
    g_tests_run++;                                       \
    printf("  [TEST] %-44s ", #name);                    \
    test_##name();                                       \
    printf("OK\n");                                      \
    g_tests_pass++;                                      \
} while (0)

/* ============================================================
 * Shared helpers
 * ============================================================ */

static px_closure* make_closure(const char* goal) {
    return px_closure_new(goal, PX_INTENT_ASSERT, NULL, NULL, NULL);
}

/* ============================================================
 * W1 / W2 — the compile and the value contract
 * ============================================================ */

static void test_w1_basic_compile(void) {
    px_graph* g = px_graph_new();
    px_estimate* offset = px_estimate_new(0.0, 1.0);
    px_region* list = px_region_new((px_rect){ 0, 0, 100, 200 }, "list");
    px_declare(g, list, PX_REL_AFFORDS, offset);

    px_wheel_intent wi;
    px_estimate* t = px_afford_compile_wheel(g, 50.0, 50.0, -3,
                                              PX_MOD_CTRL, &wi);
    assert(t == offset);
    assert(strcmp(wi.region, "list") == 0);
    assert(wi.delta == -3);
    assert(wi.modifiers == PX_MOD_CTRL);

    px_region_free(list);
    px_estimate_free(offset);
    px_graph_free(g);
}

static void test_w2_value_contract_survives_region_free(void) {
    px_graph* g = px_graph_new();
    px_estimate* offset = px_estimate_new(0.0, 1.0);
    px_region* list = px_region_new((px_rect){ 0, 0, 100, 200 }, "list");
    px_declare(g, list, PX_REL_AFFORDS, offset);

    px_wheel_intent wi;
    px_estimate* t = px_afford_compile_wheel(g, 10.0, 10.0, 5, 0, &wi);
    assert(t == offset);
    px_region_free(list);
    /* The label is EMBEDDED — the value survives the region's
     * death, so capture and replay still name what was scrolled. */
    assert(strcmp(wi.region, "list") == 0);
    assert(wi.delta == 5);

    px_estimate_free(offset);
    px_graph_free(g);
}

/* ============================================================
 * W3 — the z-scan-down (bubbling as one registry pass)
 * ============================================================ */

static void test_w3_z_scan_down_bubbling(void) {
    px_graph* g = px_graph_new();
    px_estimate* offset = px_estimate_new(0.0, 1.0);
    px_closure* select = make_closure("select");

    /* A container region affording the estimate (wheel form),
     * declared FIRST (below); an item region on top of it
     * affording a closure (press form). */
    px_region* container = px_region_new((px_rect){ 0, 0, 100, 200 },
                                          "list");
    px_region* item      = px_region_new((px_rect){ 10, 10, 30, 20 },
                                         "item1");
    px_declare(g, container, PX_REL_AFFORDS, offset);
    px_declare(g, item, PX_REL_AFFORDS, select);

    /* The press compiles the TOPMOST object — you press the item
     * you see (px_afford_compile's contract, unchanged). */
    px_pointer_intent pi;
    px_closure* pressed = px_afford_compile(g, 20.0, 20.0, 1, &pi);
    assert(pressed == select);
    assert(strcmp(pi.region, "item1") == 0);

    /* The wheel bubbles DOWN to the scrollable container — the
     * deliberate asymmetry: a press belongs to the topmost
     * object, an adjustment belongs to the container. */
    px_wheel_intent wi;
    px_estimate* t = px_afford_compile_wheel(g, 20.0, 20.0, -2, 0, &wi);
    assert(t == offset);
    assert(strcmp(wi.region, "list") == 0);

    /* A wheel over the container but OUTSIDE any item still
     * resolves the container (no bubbling needed). */
    px_estimate* t2 = px_afford_compile_wheel(g, 80.0, 150.0, 2, 0, &wi);
    assert(t2 == offset);
    assert(strcmp(wi.region, "list") == 0);

    px_region_free(item);
    px_region_free(container);
    px_estimate_free(offset);
    px_closure_free(select);
    px_graph_free(g);
}

/* ============================================================
 * W4 — the miss contract
 * ============================================================ */

static void test_w4_miss_falls_back_zeroed(void) {
    px_graph* g = px_graph_new();
    px_closure* select = make_closure("select");
    px_region* item = px_region_new((px_rect){ 0, 0, 50, 50 }, "item");
    px_declare(g, item, PX_REL_AFFORDS, select);

    px_wheel_intent wi;
    /* Poison the out-param: a stale payload must never leak
     * through the fallback path. */
    memset(&wi, 0xAB, sizeof(wi));
    px_estimate* t = px_afford_compile_wheel(g, 25.0, 25.0, 3, 0, &wi);
    assert(t == NULL);
    assert(wi.region[0] == '\0');
    assert(wi.delta == 0 && wi.modifiers == 0);

    /* Outside every region: same contract. */
    memset(&wi, 0xAB, sizeof(wi));
    t = px_afford_compile_wheel(g, 500.0, 500.0, 3, 0, &wi);
    assert(t == NULL);
    assert(wi.delta == 0);

    /* NULL graph / NULL out: NULL, no crash. */
    assert(px_afford_compile_wheel(NULL, 0, 0, 1, 0, &wi) == NULL);
    assert(px_afford_compile_wheel(g, 0, 0, 1, 0, NULL) == NULL);

    px_region_free(item);
    px_closure_free(select);
    px_graph_free(g);
}

/* ============================================================
 * W5 — last-declared-first on multiple estimates
 * ============================================================ */

static void test_w5_last_declared_estimate_wins(void) {
    px_graph* g = px_graph_new();
    px_estimate* offset = px_estimate_new(0.0, 1.0);
    px_estimate* zoom   = px_estimate_new(1.0, 1.0);
    px_region* canvas = px_region_new((px_rect){ 0, 0, 80, 80 }, "canvas");
    px_declare(g, canvas, PX_REL_AFFORDS, offset);
    px_declare(g, canvas, PX_REL_AFFORDS, zoom);

    /* The pinned rule, shared with the closure and process forms:
     * the LAST-declared edge wins (px_query returns
     * newest-first). Modifier-disambiguated multi-target routing
     * stays app-side (the compile names the region; the app may
     * query both targets) — recorded in ADR-0031. */
    px_wheel_intent wi;
    px_estimate* t = px_afford_compile_wheel(g, 40.0, 40.0, 1, 0, &wi);
    assert(t == zoom);
    assert(strcmp(wi.region, "canvas") == 0);

    px_region_free(canvas);
    px_estimate_free(offset);
    px_estimate_free(zoom);
    px_graph_free(g);
}

/* ============================================================
 * W6 — lifetime: the freed estimate is live-filtered
 * ============================================================ */

static void test_w6_freed_estimate_live_filtered(void) {
    px_graph* g = px_graph_new();
    px_estimate* dead = px_estimate_new(0.0, 1.0);
    px_estimate* live = px_estimate_new(0.0, 1.0);
    px_region* top  = px_region_new((px_rect){ 0, 0, 40, 40 }, "deadzone");
    px_region* base = px_region_new((px_rect){ 0, 0, 40, 40 }, "work");
    px_declare(g, top, PX_REL_AFFORDS, dead);
    px_declare(g, base, PX_REL_AFFORDS, live);

    px_estimate_free(dead); /* the edge now dangles — the
                             * documented hazard; the live registry
                             * answers false for it. */

    /* The wheel scans THROUGH the dead zone to the live target:
                             * pointer comparison only, never a
                             * dereference. */
    px_wheel_intent wi;
    px_estimate* t = px_afford_compile_wheel(g, 20.0, 20.0, 1, 0, &wi);
    assert(t == live);
    assert(strcmp(wi.region, "work") == 0);

    px_region_free(top);
    px_region_free(base);
    px_estimate_free(live);
    px_graph_free(g);
}

/* ============================================================
 * W7 — the pure query
 * ============================================================ */

static void test_w7_affords_estimate_query(void) {
    px_graph* g = px_graph_new();
    px_estimate* offset = px_estimate_new(0.0, 1.0);
    px_closure* select = make_closure("select");
    px_region* scrollable = px_region_new((px_rect){ 0, 0, 10, 10 }, "s");
    px_region* clickable  = px_region_new((px_rect){ 0, 20, 10, 10 }, "c");
    px_region* bare       = px_region_new((px_rect){ 0, 40, 10, 10 }, "b");
    px_declare(g, scrollable, PX_REL_AFFORDS, offset);
    px_declare(g, clickable, PX_REL_AFFORDS, select);

    assert(px_region_affords_estimate(g, scrollable));
    assert(!px_region_affords_estimate(g, clickable));
    assert(!px_region_affords_estimate(g, bare));
    assert(!px_region_affords_estimate(g, NULL));
    assert(!px_region_affords_estimate(NULL, scrollable));

    px_region_free(scrollable);
    px_region_free(clickable);
    px_region_free(bare);
    px_estimate_free(offset);
    px_closure_free(select);
    px_graph_free(g);
}

/* ============================================================
 * W8 — the third projection: the hint renderer's wheel color
 * ============================================================ */

static void test_w8_hint_third_color(void) {
    px_graph* g = px_graph_new();
    px_estimate* offset = px_estimate_new(0.0, 1.0);
    px_closure* act = make_closure("act");
    px_region* scr = px_region_new((px_rect){ 2, 2, 16, 8 }, "scrollme");
    px_region* act_region = px_region_new((px_rect){ 2, 12, 16, 8 }, "pressme");
    px_region* both = px_region_new((px_rect){ 2, 22, 16, 8 }, "both");
    px_declare(g, scr, PX_REL_AFFORDS, offset);
    px_declare(g, act_region, PX_REL_AFFORDS, act);
    /* Dual form: closure + estimate — the press form owns the
     * outline; the wheel color shows only when no press form
     * serves the region. */
    px_declare(g, both, PX_REL_AFFORDS, act);
    px_declare(g, both, PX_REL_AFFORDS, offset);

    px_fb* fb = px_fb_new(24, 34);
    int hinted = px_afford_draw_hints(g, fb, NULL);
    assert(hinted == 3);

    uint32_t wheel_c   = PX_WARNING;
    uint32_t closure_c = PX_ACCENT;
    /* scr: the wheel color on its 1px perimeter. */
    assert(px_fb_get_pixel(fb, 2, 2) == wheel_c);
    assert(px_fb_get_pixel(fb, 17, 9) == wheel_c);
    assert(px_fb_get_pixel(fb, 5, 5) != wheel_c); /* interior */
    /* act_region: the closure color. */
    assert(px_fb_get_pixel(fb, 2, 12) == closure_c);
    /* both: closure wins over wheel (the press form). */
    assert(px_fb_get_pixel(fb, 2, 22) == closure_c);
    assert(px_fb_get_pixel(fb, 2, 22) != wheel_c);

    px_fb_free(fb);
    px_region_free(scr);
    px_region_free(act_region);
    px_region_free(both);
    px_estimate_free(offset);
    px_closure_free(act);
    px_graph_free(g);
}

/* ============================================================
 * W9 — the a11y projection (the DRAGGABLE discipline)
 * ============================================================ */

static void test_w9_a11y_state_derivation(void) {
    px_graph* g = px_graph_new();
    px_estimate* offset = px_estimate_new(0.0, 1.0);
    px_region* scr = px_region_new((px_rect){ 0, 0, 10, 10 }, "list");
    px_declare(g, scr, PX_REL_AFFORDS, offset);

    /* The app never hand-sets the bit: it derives it from the
     * same graph query, exactly the px_region_affords_process ->
     * PX_A11Y_STATE_DRAGGABLE discipline (a11y_bridge_atspi.c).
     */
    px_a11y* a = px_a11y_new(NULL); /* headless: the no-op context */
    px_a11y_set_role(a, PX_A11Y_ROLE_LIST);
    px_a11y_state state = px_a11y_get_state(a);
    if (px_region_affords_estimate(g, scr)) {
        state |= PX_A11Y_STATE_SCROLLABLE;
    }
    px_a11y_set_state(a, state | PX_A11Y_STATE_ENABLED);
    assert(px_a11y_get_state(a) & PX_A11Y_STATE_SCROLLABLE);
    assert(px_a11y_get_state(a) & PX_A11Y_STATE_ENABLED);
    assert(PX_A11Y_STATE_SCROLLABLE > PX_A11Y_STATE_DRAGGABLE); /* the free bit 1<<7 */

    px_a11y_free(a);
    px_region_free(scr);
    px_estimate_free(offset);
    px_graph_free(g);
}

/* ============================================================
 * W10 — find_by_label (ADR-0033's setup-time half)
 * ============================================================ */

static void test_w10_find_by_label(void) {
    px_region* first  = px_region_new((px_rect){ 0, 0, 10, 10 }, "dup");
    px_region* second = px_region_new((px_rect){ 0, 20, 10, 10 }, "dup");
    px_region* unique = px_region_new((px_rect){ 0, 40, 10, 10 }, "unique");

    /* Exact match. */
    assert(px_region_find_by_label("unique") == unique);
    /* Newest-declared wins on duplicates — the z-order rule. */
    assert(px_region_find_by_label("dup") == second);
    assert(px_region_find_by_label("dup") != first);
    /* The typo case: NULL at setup, not a silent miss at click
     * time — the visible half of the label defense. */
    assert(px_region_find_by_label("uniqu") == NULL);
    assert(px_region_find_by_label("") == NULL);
    assert(px_region_find_by_label(NULL) == NULL);

    px_region_free(first);
    px_region_free(second);
    px_region_free(unique);
}

/* ============================================================
 * W11 — the app-level routing decision (the APP_ROUTE style,
 * test_keyboard_channel.c section C's precedent)
 * ============================================================ */

/* The exact decision px_app_run runs on PX_EV_WHEEL, verbatim:
 * compile first (graph + hook), the raw fallback otherwise. */
typedef struct {
    px_estimate* offset;
    int  intent_hits;
    int  raw_hits;
    char last_region[PX_REGION_LABEL_MAX];
    int  last_delta;
} WheelApp;

static bool on_wheel_intent(const px_wheel_intent* wi, px_estimate* target,
                             void* user) {
    WheelApp* app = (WheelApp*)user;
    app->intent_hits++;
    snprintf(app->last_region, sizeof(app->last_region), "%s", wi->region);
    app->last_delta = wi->delta;
    /* The unit conversion is the app's: ticks to items here. */
    px_estimate_set(target, px_estimate_value(target) + wi->delta, 1.0);
    return true;
}

static bool on_raw_wheel(int x, int y, int dy, void* user) {
    WheelApp* app = (WheelApp*)user;
    (void)x; (void)y; (void)dy;
    app->raw_hits++;
    return true;
}

static void test_w11_app_level_routing_decision(void) {
    px_graph* g = px_graph_new();
    px_estimate* offset = px_estimate_new(0.0, 1.0);
    px_region* list = px_region_new((px_rect){ 0, 0, 100, 100 }, "list");
    px_declare(g, list, PX_REL_AFFORDS, offset);

    WheelApp app = { offset, 0, 0, {0}, 0 };

    /* The route replicated from app.c's PX_EV_WHEEL case. */
#define APP_WHEEL_ROUTE(desc, x, y, dy, mods)                            \
    do {                                                                  \
        if ((desc)->intent_graph && (desc)->on_wheel_intent) {            \
            px_wheel_intent _wi;                                          \
            px_estimate* _t = px_afford_compile_wheel(                   \
                (desc)->intent_graph, (double)(x), (double)(y),          \
                (dy), (mods), &_wi);                                      \
            if (_t) {                                                     \
                if ((desc)->on_wheel_intent(&_wi, _t, (desc)->user)) {    \
                    /* event_changed = true */                            \
                }                                                         \
                break;                                                    \
            }                                                              \
        }                                                                  \
        if ((desc)->on_wheel) (desc)->on_wheel((x), (y), (dy),            \
                                               (desc)->user);             \
    } while (0)

    px_app_desc desc;
    memset(&desc, 0, sizeof(desc));
    desc.intent_graph = g;
    desc.on_wheel_intent = on_wheel_intent;
    desc.on_wheel = on_raw_wheel;
    desc.user = &app;

    /* A wheel over the list: the compiled path. */
    APP_WHEEL_ROUTE(&desc, 50, 50, -2, 0);
    assert(app.intent_hits == 1 && app.raw_hits == 0);
    assert(strcmp(app.last_region, "list") == 0);
    assert(app.last_delta == -2);
    assert(px_estimate_value(offset) == -2.0);

    /* A wheel outside every region: the raw fallback. */
    APP_WHEEL_ROUTE(&desc, 500, 500, 3, 0);
    assert(app.intent_hits == 1 && app.raw_hits == 1);
    assert(px_estimate_value(offset) == -2.0); /* untouched */

    /* Without intent_graph: the raw surface only (ADR-0022's
     * split). */
    desc.intent_graph = NULL;
    APP_WHEEL_ROUTE(&desc, 50, 50, 1, 0);
    assert(app.intent_hits == 1 && app.raw_hits == 2);

    /* Without the semantic hook: compiled wheels fall back to
     * raw like unresolved ones (the declared NULL contract). */
    desc.intent_graph = g;
    desc.on_wheel_intent = NULL;
    APP_WHEEL_ROUTE(&desc, 50, 50, 1, 0);
    assert(app.intent_hits == 1 && app.raw_hits == 3);

    px_region_free(list);
    px_estimate_free(offset);
    px_graph_free(g);
}

/* ============================================================
 * main
 * ============================================================ */

int main(void) {
    printf("test_wheel — the wheel form (ADR-0031) + label defense (ADR-0033)\n");
    printf("======================================================================\n");
    printf("Validates: the compile, the value contract, the z-scan-down,\n");
    printf("           the miss/fallback, lifetime filtering, the three\n");
    printf("           projections (compile, hints, a11y), find_by_label,\n");
    printf("           and the exact app-level routing decision.\n\n");

    TEST(w1_basic_compile);
    TEST(w2_value_contract_survives_region_free);
    TEST(w3_z_scan_down_bubbling);
    TEST(w4_miss_falls_back_zeroed);
    TEST(w5_last_declared_estimate_wins);
    TEST(w6_freed_estimate_live_filtered);
    TEST(w7_affords_estimate_query);
    TEST(w8_hint_third_color);
    TEST(w9_a11y_state_derivation);
    TEST(w10_find_by_label);
    TEST(w11_app_level_routing_decision);

    printf("\n--------------------------------\n");
    printf("%d/%d passed\n", g_tests_pass, g_tests_run);
    return g_tests_pass == g_tests_run ? 0 : 1;
}
