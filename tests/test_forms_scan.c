/*
 * test_forms_scan.c — the batch afford-forms scan (ADR-0032)
 *
 * V1 measured the per-region hint path at 7.7 ms for a thousand
 * regions — half the 16 ms frame budget — because every
 * px_region_affords_* query walks the whole edge list twice. The
 * scan replaces the per-region loop with ONE edge pass; this
 * suite pins that the replacement is an EQUIVALENT projection,
 * not a behavioral change:
 *
 *   S1 — equivalence: for a mixed graph (closure / process /
 *        estimate / mixed / bare regions), the scan's per-region
 *        forms equal the OR of the per-region queries
 *
 *   S2 — report order: registry order, newest first — the order
 *        the per-region loop iterated, so hint pixels are
 *        byte-identical
 *
 *   S3 — forms OR: one region, three kinds of targets — all
 *        three bits report
 *
 *   S4 — one report per region: a region with several edges of
 *        the same kind reports once, not once per edge
 *
 *   S5 — degenerate inputs: NULL graph, NULL callback, empty
 *        registry, empty graph — 0, no crash
 *
 *   S6 — randomized equivalence: 200 seeded random graphs, the
 *        scan vs the per-region queries — zero divergence (the
 *        V-series property style)
 *
 *   S7 — bidirectional fidelity: a REVERSED declaration (target
 *        AFFORDS region) counts for the region — px_query's
 *        bidirectional matching, held exact
 *
 *   S8 — lifetime: a freed estimate target classifies as
 *        nothing (live filter); a dangling region endpoint is
 *        ballast, never reported, never dereferenced
 *
 *   S9 — single-pass accounting: the scan examines each AFFORDS
 *        edge exactly once — the edge counter proves the O(E)
 *        walk that justifies the whole change
 *
 * Build (or: make test_forms_scan):
 *   cc -std=c17 -I include tests/test_forms_scan.c \
 *      src/relation.c src/estimate.c src/closure.c src/undo.c \
 *      src/perception.c src/feedback.c src/hit.c -lm \
 *      -o build/test_forms_scan
 */
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "planex/planex.h"
#include "planex/px_test_seed.h"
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

/* xorshift64 — deterministic on every platform (the V-series
 * experiment style; no platform rand()). Seed via PX_TEST_SEED
 * (ADR-0061 P1; default keeps the historical bit-stream). */
static unsigned long long g_rng = 0x9E3779B97F4A7C15ULL;
static unsigned long long rng_next(void) {
    unsigned long long x = g_rng;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    g_rng = x;
    return x;
}

/* ============================================================
 * The per-region reference path (the code the scan replaces)
 * ============================================================ */

static unsigned per_region_forms(px_graph* g, px_region* r) {
    unsigned f = 0;
    if (px_region_affords_process(g, r)) f |= PX_AFFORD_FORM_PROCESS;
    if (px_region_affords_closure(g, r)) f |= PX_AFFORD_FORM_CLOSURE;
    if (px_region_affords_estimate(g, r)) f |= PX_AFFORD_FORM_ESTIMATE;
    return f;
}

/* ============================================================
 * Shared fixtures
 * ============================================================ */

typedef struct {
    px_region* scr;      /* estimate form only                     */
    px_region* btn;      /* closure form only                      */
    px_region* slider;   /* process form only                      */
    px_region* both;     /* closure + estimate                     */
    px_region* triple;   /* closure + process + estimate            */
    px_region* bare;     /* no edges                                */
} Fixture6;

static void fixture6_new(Fixture6* f, px_graph** g_out,
                         px_estimate** e_out, px_closure** c_out,
                         px_interaction** i_out) {
    px_graph* g = px_graph_new();
    px_estimate* e = px_estimate_new(0.0, 1.0);
    px_closure* c = px_closure_new("act", PX_INTENT_ASSERT,
                                   NULL, NULL, NULL);
    px_interaction* i = px_interaction_new("drag", 8);

    /* Creation order (oldest first): scr, btn, slider, both,
     * triple, bare. Registry order (newest first) is the exact
     * reverse. */
    f->scr    = px_region_new((px_rect){ 0,  0, 10, 10 }, "scr");
    f->btn    = px_region_new((px_rect){ 0, 20, 10, 10 }, "btn");
    f->slider = px_region_new((px_rect){ 0, 40, 10, 10 }, "slider");
    f->both   = px_region_new((px_rect){ 0, 60, 10, 10 }, "both");
    f->triple = px_region_new((px_rect){ 0, 80, 10, 10 }, "triple");
    f->bare   = px_region_new((px_rect){ 0, 100, 10, 10 }, "bare");

    px_declare(g, f->scr, PX_REL_AFFORDS, e);
    px_declare(g, f->btn, PX_REL_AFFORDS, c);
    px_declare(g, f->slider, PX_REL_AFFORDS, i);
    px_declare(g, f->both, PX_REL_AFFORDS, c);
    px_declare(g, f->both, PX_REL_AFFORDS, e);
    px_declare(g, f->triple, PX_REL_AFFORDS, c);
    px_declare(g, f->triple, PX_REL_AFFORDS, i);
    px_declare(g, f->triple, PX_REL_AFFORDS, e);

    *g_out = g; *e_out = e; *c_out = c; *i_out = i;
}

static void fixture6_free(Fixture6* f, px_graph* g, px_estimate* e,
                          px_closure* c, px_interaction* i) {
    px_region_free(f->scr);
    px_region_free(f->btn);
    px_region_free(f->slider);
    px_region_free(f->both);
    px_region_free(f->triple);
    px_region_free(f->bare);
    px_estimate_free(e);
    px_closure_free(c);
    px_interaction_free(i);
    px_graph_free(g);
}

/* The scan sink: record (label, forms) pairs in report order. */
#define MAX_REPORTS 64
typedef struct {
    const char* labels[MAX_REPORTS];
    unsigned    forms[MAX_REPORTS];
    int         count;
} ReportLog;

static void log_report(px_region* r, unsigned forms, void* user) {
    ReportLog* log = (ReportLog*)user;
    assert(log->count < MAX_REPORTS);
    log->labels[log->count] = px_region_label(r);
    log->forms[log->count] = forms;
    log->count++;
}

static int log_index_of(const ReportLog* log, const char* label) {
    for (int i = 0; i < log->count; i++) {
        if (strcmp(log->labels[i], label) == 0) return i;
    }
    return -1;
}

/* ============================================================
 * S1 — equivalence on the mixed fixture
 * ============================================================ */

static void test_s1_equivalence_mixed_graph(void) {
    Fixture6 f; px_graph* g; px_estimate* e; px_closure* c;
    px_interaction* i;
    fixture6_new(&f, &g, &e, &c, &i);

    ReportLog log = { {0}, {0}, 0 };
    int n = px_afford_forms_scan(g, log_report, &log);
    /* bare affords nothing → not reported; the other five are. */
    assert(n == 5 && log.count == 5);
    assert(log_index_of(&log, "bare") == -1);

    struct { const char* label; unsigned want; } want[] = {
        { "scr",    PX_AFFORD_FORM_ESTIMATE },
        { "btn",    PX_AFFORD_FORM_CLOSURE  },
        { "slider", PX_AFFORD_FORM_PROCESS  },
        { "both",   PX_AFFORD_FORM_CLOSURE | PX_AFFORD_FORM_ESTIMATE },
        { "triple", PX_AFFORD_FORM_CLOSURE | PX_AFFORD_FORM_PROCESS
                  | PX_AFFORD_FORM_ESTIMATE },
    };
    for (size_t k = 0; k < sizeof(want) / sizeof(want[0]); k++) {
        int idx = log_index_of(&log, want[k].label);
        assert(idx >= 0);
        assert(log.forms[idx] == want[k].want);
        /* The reference path agrees, region by region. */
        px_region* r = px_region_find_by_label(want[k].label);
        assert(r);
        assert(per_region_forms(g, r) == want[k].want);
    }

    fixture6_free(&f, g, e, c, i);
}

/* ============================================================
 * S2 — report order: registry order (newest first)
 * ============================================================ */

static void test_s2_registry_order_newest_first(void) {
    Fixture6 f; px_graph* g; px_estimate* e; px_closure* c;
    px_interaction* i;
    fixture6_new(&f, &g, &e, &c, &i);

    ReportLog log = { {0}, {0}, 0 };
    px_afford_forms_scan(g, log_report, &log);
    /* bare (newest) is absent; the newest AFFORDED region is
     * triple (created 5th of 6), then both, slider, btn, scr —
     * the exact order the per-region loop iterated. */
    assert(log.count == 5);
    assert(strcmp(log.labels[0], "triple") == 0);
    assert(strcmp(log.labels[1], "both")   == 0);
    assert(strcmp(log.labels[2], "slider") == 0);
    assert(strcmp(log.labels[3], "btn")    == 0);
    assert(strcmp(log.labels[4], "scr")    == 0);

    fixture6_free(&f, g, e, c, i);
}

/* ============================================================
 * S3/S4 — the OR and the once-only report
 * ============================================================ */

static void test_s3_forms_or_all_three(void) {
    Fixture6 f; px_graph* g; px_estimate* e; px_closure* c;
    px_interaction* i;
    fixture6_new(&f, &g, &e, &c, &i);

    ReportLog log = { {0}, {0}, 0 };
    px_afford_forms_scan(g, log_report, &log);
    int idx = log_index_of(&log, "triple");
    assert(idx >= 0);
    assert(log.forms[idx] ==
           (PX_AFFORD_FORM_CLOSURE | PX_AFFORD_FORM_PROCESS |
            PX_AFFORD_FORM_ESTIMATE));

    fixture6_free(&f, g, e, c, i);
}

static void test_s4_one_report_per_region(void) {
    px_graph* g = px_graph_new();
    px_estimate* e1 = px_estimate_new(0.0, 1.0);
    px_estimate* e2 = px_estimate_new(0.0, 1.0);
    px_closure* c = px_closure_new("act", PX_INTENT_ASSERT,
                                   NULL, NULL, NULL);
    px_region* r = px_region_new((px_rect){ 0, 0, 10, 10 }, "multi");
    /* Three same-kind edges (newer estimates, another closure):
     * the region still reports ONCE. */
    px_declare(g, r, PX_REL_AFFORDS, e1);
    px_declare(g, r, PX_REL_AFFORDS, e2);
    px_declare(g, r, PX_REL_AFFORDS, c);

    ReportLog log = { {0}, {0}, 0 };
    int n = px_afford_forms_scan(g, log_report, &log);
    assert(n == 1 && log.count == 1);
    assert(log.forms[0] ==
           (PX_AFFORD_FORM_CLOSURE | PX_AFFORD_FORM_ESTIMATE));

    px_region_free(r);
    px_estimate_free(e1);
    px_estimate_free(e2);
    px_closure_free(c);
    px_graph_free(g);
}

/* ============================================================
 * S5 — degenerate inputs
 * ============================================================ */

static void test_s5_degenerate_inputs(void) {
    Fixture6 f; px_graph* g; px_estimate* e; px_closure* c;
    px_interaction* i;
    fixture6_new(&f, &g, &e, &c, &i);

    ReportLog log = { {0}, {0}, 0 };
    assert(px_afford_forms_scan(NULL, log_report, &log) == 0);
    assert(px_afford_forms_scan(g, NULL, &log) == 0);

    /* An empty graph with a populated registry: nothing to
     * aggregate, nothing to report. */
    px_graph* empty = px_graph_new();
    ReportLog log2 = { {0}, {0}, 0 };
    assert(px_afford_forms_scan(empty, log_report, &log2) == 0);
    px_graph_free(empty);

    /* A registry with NO regions: early out. */
    px_region* only = f.scr;
    px_region_free(only); px_region_free(f.btn);
    px_region_free(f.slider); px_region_free(f.both);
    px_region_free(f.triple); px_region_free(f.bare);
    f.scr = f.btn = f.slider = f.both = f.triple = f.bare = NULL;
    ReportLog log3 = { {0}, {0}, 0 };
    assert(px_afford_forms_scan(g, log_report, &log3) == 0);

    px_estimate_free(e);
    px_closure_free(c);
    px_interaction_free(i);
    px_graph_free(g);
}

/* ============================================================
 * S6 — randomized equivalence (the property style)
 * ============================================================ */

static void test_s6_randomized_equivalence_200(void) {
    for (int trial = 0; trial < 200; trial++) {
        px_graph* g = px_graph_new();
        px_estimate* es[4]  = {0};
        px_closure*  cs[4]  = {0};
        px_interaction* is[4] = {0};
        px_region* rs[8] = {0};
        int n_e = 0, n_c = 0, n_i = 0, n_r = 0;

        for (int k = 0; k < 4; k++) {
            es[k] = px_estimate_new(0.0, 1.0); n_e++;
            cs[k] = px_closure_new("a", PX_INTENT_ASSERT,
                                   NULL, NULL, NULL); n_c++;
            is[k] = px_interaction_new("d", 8); n_i++;
        }
        for (int k = 0; k < 8; k++) {
            char label[16];
            snprintf(label, sizeof(label), "r%d", k);
            rs[k] = px_region_new(
                (px_rect){ 0.0f, (float)k * 10.0f, 10.0f, 10.0f },
                label);
            n_r++;
        }
        /* Random edges: each region gets 0..3 edges of random
         * kind, plus occasional reversed declarations. */
        for (int k = 0; k < 8; k++) {
            int n_edges = (int)(rng_next() % 4);
            for (int j = 0; j < n_edges; j++) {
                int pick = (int)(rng_next() % 3);
                void* target = pick == 0 ? (void*)es[rng_next() % 4]
                           : pick == 1 ? (void*)cs[rng_next() % 4]
                                       : (void*)is[rng_next() % 4];
                if (rng_next() % 8 == 0) {
                    /* reversed: target AFFORDS region */
                    px_declare(g, target, PX_REL_AFFORDS, rs[k]);
                } else {
                    px_declare(g, rs[k], PX_REL_AFFORDS, target);
                }
            }
        }

        /* The scan's answers must equal the per-region path's
         * answers for EVERY region, on every trial. */
        ReportLog log = { {0}, {0}, 0 };
        int n = px_afford_forms_scan(g, log_report, &log);
        int expected_reports = 0;
        for (int k = 0; k < 8; k++) {
            unsigned want = per_region_forms(g, rs[k]);
            int idx = log_index_of(&log, px_region_label(rs[k]));
            if (want == 0) {
                assert(idx == -1);
            } else {
                assert(idx >= 0);
                assert(log.forms[idx] == want);
                expected_reports++;
            }
        }
        assert(n == expected_reports);

        for (int k = 0; k < 4; k++) {
            px_estimate_free(es[k]);
            px_closure_free(cs[k]);
            px_interaction_free(is[k]);
        }
        for (int k = 0; k < 8; k++) px_region_free(rs[k]);
        px_graph_free(g);
    }
}

/* ============================================================
 * S7 — bidirectional fidelity (the reversed declaration)
 * ============================================================ */

static void test_s7_bidirectional_reversed_edge(void) {
    px_graph* g = px_graph_new();
    px_closure* c = px_closure_new("act", PX_INTENT_ASSERT,
                                   NULL, NULL, NULL);
    px_region* r = px_region_new((px_rect){ 0, 0, 10, 10 }, "rev");
    /* The REVERSED declaration — px_query matches it from either
     * endpoint, so px_region_affords_closure says true; the scan
     * must agree exactly. */
    px_declare(g, c, PX_REL_AFFORDS, r);
    assert(px_region_affords_closure(g, r));

    ReportLog log = { {0}, {0}, 0 };
    int n = px_afford_forms_scan(g, log_report, &log);
    assert(n == 1);
    assert(log.forms[0] == PX_AFFORD_FORM_CLOSURE);

    px_region_free(r);
    px_closure_free(c);
    px_graph_free(g);
}

/* ============================================================
 * S8 — lifetime: freed targets and dangling sources
 * ============================================================ */

static void test_s8_freed_target_dangling_source(void) {
    px_graph* g = px_graph_new();
    px_estimate* dead = px_estimate_new(0.0, 1.0);
    px_region* r = px_region_new((px_rect){ 0, 0, 10, 10 }, "deadzone");

    px_declare(g, r, PX_REL_AFFORDS, dead);
    px_estimate_free(dead); /* the edge dangles — the documented
                             * hazard; the live registry filters. */

    /* The per-region path: no estimate form. */
    assert(!px_region_affords_estimate(g, r));

    /* The scan: same answer — the freed target classifies as
     * nothing, the region reports nothing. */
    ReportLog log = { {0}, {0}, 0 };
    int n = px_afford_forms_scan(g, log_report, &log);
    assert(n == 0 && log.count == 0);

    /* A dangling REGION source (freed region, edge left behind):
     * ballast in the table, never reported, never dereferenced.
     */
    px_region_free(r);
    n = px_afford_forms_scan(g, log_report, &log);
    assert(n == 0); /* the registry no longer names it */

    px_graph_free(g);
}

/* ============================================================
 * S9 — single-pass accounting: each AFFORDS edge, once
 * ============================================================ */

static void test_s9_single_pass_edge_accounting(void) {
    px_graph* g = px_graph_new();
    px_estimate* e = px_estimate_new(0.0, 1.0);
    px_closure* c = px_closure_new("act", PX_INTENT_ASSERT,
                                   NULL, NULL, NULL);
    px_region* r1 = px_region_new((px_rect){ 0, 0, 10, 10 }, "a");
    px_region* r2 = px_region_new((px_rect){ 0, 20, 10, 10 }, "b");
    /* 2 AFFORDS edges + 2 TRIGGERS edges (the walk must skip
     * non-matching kinds but still COUNT them as examined). */
    px_declare(g, r1, PX_REL_AFFORDS, e);
    px_declare(g, r2, PX_REL_AFFORDS, c);
    px_declare(g, r1, PX_REL_TRIGGERS, c);
    px_declare(g, r2, PX_REL_TRIGGERS, c);

    /* TRIGGERS: does px_declare(a, TRIGGERS, b) with closure
     * targets type-check? TRIGGERS edges name closures, yes. */

    unsigned long long before = px_relation_edges_walked();
    ReportLog sink = { {0}, {0}, 0 };
    px_afford_forms_scan(g, log_report, &sink);
    unsigned long long walked = px_relation_edges_walked() - before;

    /* Every edge examined exactly once: 4 edges total. */
    assert(walked == 4);

    px_region_free(r1);
    px_region_free(r2);
    px_estimate_free(e);
    px_closure_free(c);
    px_graph_free(g);
}

/* ============================================================
 * main
 * ============================================================ */

int main(void) {
    /* PX_TEST_SEED protocol (ADR-0061 P1): override for exploratory
     * runs; unset -> the historical default, bit-identical stream. */
    g_rng = px_test_seed("test_forms_scan", g_rng);
    printf("test_forms_scan — the batch afford-forms scan (ADR-0032)\n");
    printf("=========================================================\n");
    printf("Validates: equivalence with the per-region path, report\n");
    printf("           order, forms OR, once-only, degenerate inputs,\n");
    printf("           randomized graphs, bidirectional matching,\n");
    printf("           lifetime safety, single-pass accounting.\n\n");

    TEST(s1_equivalence_mixed_graph);
    TEST(s2_registry_order_newest_first);
    TEST(s3_forms_or_all_three);
    TEST(s4_one_report_per_region);
    TEST(s5_degenerate_inputs);
    TEST(s6_randomized_equivalence_200);
    TEST(s7_bidirectional_reversed_edge);
    TEST(s8_freed_target_dangling_source);
    TEST(s9_single_pass_edge_accounting);

    printf("\n--------------------------------\n");
    printf("%d/%d passed\n", g_tests_pass, g_tests_run);
    if (g_tests_pass != g_tests_run) {
        px_test_seed_print("test_forms_scan", g_rng);
        return 1;
    }
    return 0;
}
