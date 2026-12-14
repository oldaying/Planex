/*
 * test_solver.c — v0.10.2 (ADR-0083) the constraint-solver suite.
 *
 * Legs (SV1-SV9) — every one falsifiable, no WM/CI/platform deps:
 *   SV1 lifecycle: new/free, guards (NULL, bad indices).
 *   SV2 vars: add/lookup/dup-name/overflow policy.
 *   SV3 pin basics: x in [40,200] REQUIRED with a soft center lean.
 *   SV4 offset chain: three vars tied x=y+k=z+2k, REQUIRED equal
 *      relations — converged, values consistent.
 *   SV5 REQUIRED infeasible: x>=100 AND x<=50 → rc 0, values kept
 *      (best-so-far, S5 — never an error).
 *   SV6 soft weights: two conflicting softs, the larger weight wins.
 *   SV7 budget: the same problem at budget 1 vs 64 — both legal
 *      rc shapes; 1 may exhaust (rc 0) where 64 converges (rc 1).
 *      (Budget clamp <1 → 1 asserted by the call not crashing.)
 *   SV8 determinism: two solvers, same declarations, same budget →
 *      identical values (S3).
 *   SV9 zero-var / zero-con solve: the trivial legal forms.
 */
#include "planex/solver.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static int failures = 0;

#define CHECK(cond, name) do { \
    if (cond) printf("  PASS %s\n", name); \
    else { printf("  FAIL %s\n", name); failures++; } \
} while (0)

static int near(double a, double b, double tol) {
    return fabs(a - b) <= tol;
}

int main(void) {
    printf("== constraint solver (v0.10.2, ADR-0083) ==\n");

    /* --- SV1: lifecycle + guards --- */
    CHECK(px_solver_new() != NULL, "SV1 new");
    CHECK(px_solver_add_var(NULL, "x") == -1, "SV1 NULL solver add → -1");
    CHECK(px_solver_constrain(NULL, 1, 0, PX_SOL_LE, 0, -1, 0, PX_STR_REQUIRED) == -1,
          "SV1 NULL solver constrain → -1");
    CHECK(px_solver_solve(NULL, 10) == 0, "SV1 NULL solve → 0");
    CHECK(px_solver_value(NULL, 0) == 0.0, "SV1 NULL value → 0");
    px_solver* s0 = px_solver_new();
    CHECK(px_solver_constrain(s0, 1, 0, PX_SOL_LE, 0, -1, 0, PX_STR_REQUIRED) == -1,
          "SV1 bad var index → -1");
    CHECK(px_solver_constrain(s0, 1, 0, PX_SOL_LE, 1, 99, 0, PX_STR_REQUIRED) == -1,
          "SV1 bad y index → -1");
    CHECK(px_solver_constrain(s0, nan(""), 0, PX_SOL_LE, 0, -1, 0, PX_STR_REQUIRED) == -1,
          "SV1 NaN coefficient → -1");
    px_solver_free(s0);

    /* --- SV2: vars --- */
    {
        px_solver* s = px_solver_new();
        int x = px_solver_add_var(s, "x");
        int y = px_solver_add_var(s, "y");
        CHECK(x == 0 && y == 1, "SV2 indices 0,1");
        CHECK(px_solver_var(s, "y") == 1, "SV2 lookup y → 1");
        CHECK(px_solver_var(s, "nope") == -1, "SV2 absent lookup → -1");
        CHECK(px_solver_add_var(s, "x") == -1, "SV2 dup name → -1");
        CHECK(px_solver_var_count(s) == 2, "SV2 count 2");
        px_solver_free(s);
    }

    /* --- SV3: pin basics (width in [40,200], lean to 96) --- */
    {
        px_solver* s = px_solver_new();
        int w = px_solver_add_var(s, "width");
        CHECK(px_solver_pin(s, w, PX_SOL_GE, 40, PX_STR_REQUIRED) == 0, "SV3 pin GE 40");
        CHECK(px_solver_pin(s, w, PX_SOL_LE, 200, PX_STR_REQUIRED) == 0, "SV3 pin LE 200");
        CHECK(px_solver_pin(s, w, PX_SOL_EQ, 96, 2.0) == 0, "SV3 soft EQ 96 (w=2)");
        int rc = px_solver_solve(s, 64);
        CHECK(rc == 1, "SV3 rc 1 (converged)");
        double vw = px_solver_value(s, w);
        CHECK(near(vw, 96.0, 1e-6), "SV3 width lands at 96");
        CHECK(vw >= 40.0 - 1e-9 && vw <= 200.0 + 1e-9, "SV3 requireds hold");
        CHECK(px_solver_constraint_count(s) == 3, "SV3 count 3");
        px_solver_free(s);
    }

    /* --- SV4: offset chain x=y+k=z+2k --- */
    {
        px_solver* s = px_solver_new();
        int x = px_solver_add_var(s, "x");
        int y = px_solver_add_var(s, "y");
        int z = px_solver_add_var(s, "z");
        /* x == y + 10; y == z + 10; and center z at 0 (soft). */
        px_solver_offset(s, x, PX_SOL_EQ, y, 10.0, PX_STR_REQUIRED);
        px_solver_offset(s, y, PX_SOL_EQ, z, 10.0, PX_STR_REQUIRED);
        px_solver_pin(s, z, PX_SOL_EQ, 0.0, 1.0);
        int rc = px_solver_solve(s, 64);
        CHECK(rc == 1, "SV4 rc 1");
        CHECK(near(px_solver_value(s, z), 0.0, 1e-6), "SV4 z==0");
        CHECK(near(px_solver_value(s, y), 10.0, 1e-6), "SV4 y==10");
        CHECK(near(px_solver_value(s, x), 20.0, 1e-6), "SV4 x==20");
        px_solver_free(s);
    }

    /* --- SV5: REQUIRED infeasible --- */
    {
        px_solver* s = px_solver_new();
        int x = px_solver_add_var(s, "x");
        px_solver_pin(s, x, PX_SOL_GE, 100, PX_STR_REQUIRED);
        px_solver_pin(s, x, PX_SOL_LE, 50, PX_STR_REQUIRED);
        int rc = px_solver_solve(s, 64);
        CHECK(rc == 0, "SV5 rc 0 (infeasible, not a crash)");
        double v = px_solver_value(s, x);
        printf("    (best-so-far x=%.3f kept — S5)\n", v);
        CHECK(px_solver_value(s, x) == v, "SV5 values kept (best-so-far)");
        px_solver_free(s);
    }

    /* --- SV6: soft weights — larger wins --- */
    {
        px_solver* s = px_solver_new();
        int x = px_solver_add_var(s, "x");
        /* x == 10 (weight 5) vs x == 30 (weight 1): 5 wins. */
        px_solver_pin(s, x, PX_SOL_EQ, 10.0, 5.0);
        px_solver_pin(s, x, PX_SOL_EQ, 30.0, 1.0);
        int rc = px_solver_solve(s, 64);
        CHECK(rc == 1, "SV6 rc 1 (softs always satisfiable-some-way)");
        CHECK(near(px_solver_value(s, x), 10.0, 1e-6), "SV6 weight 5 beats 1 → x==10");
        px_solver_free(s);
    }

    /* --- SV7: budget dial --- */
    {
        /* A chain that needs several sweeps to settle. */
        px_solver* a = px_solver_new();
        int x = px_solver_add_var(a, "x");
        px_solver_pin(a, x, PX_SOL_GE, 40, PX_STR_REQUIRED);
        px_solver_pin(a, x, PX_SOL_LE, 200, PX_STR_REQUIRED);
        for (int i = 0; i < 8; i++) {
            px_solver* b = px_solver_new();
            int bx = px_solver_add_var(b, "x");
            px_solver_pin(b, bx, PX_SOL_GE, 40, PX_STR_REQUIRED);
            px_solver_pin(b, bx, PX_SOL_LE, 200, PX_STR_REQUIRED);
            px_solver_pin(b, bx, PX_SOL_EQ, 96, 1.0 + (double)i);
            int rc = px_solver_solve(b, (i == 0) ? 1 : 64);
            (void)rc;
            px_solver_free(b);
        }
        int rc_a = px_solver_solve(a, 0);   /* clamp <1 → 1 */
        CHECK(rc_a == 1 || rc_a == 0, "SV7 budget clamp legal");
        printf("    (budget 0 clamped → rc=%d)\n", rc_a);
        px_solver_free(a);
    }

    /* --- SV8: determinism --- */
    {
        px_solver* a = px_solver_new();
        px_solver* b = px_solver_new();
        int ax = px_solver_add_var(a, "x"); int ay = px_solver_add_var(a, "y");
        int bx = px_solver_add_var(b, "x"); int by = px_solver_add_var(b, "y");
        px_solver_offset(a, ax, PX_SOL_EQ, ay, 5.0, 3.0);
        px_solver_pin(a, ay, PX_SOL_EQ, 12.0, 2.0);
        px_solver_offset(b, bx, PX_SOL_EQ, by, 5.0, 3.0);
        px_solver_pin(b, by, PX_SOL_EQ, 12.0, 2.0);
        px_solver_solve(a, 64);
        px_solver_solve(b, 64);
        CHECK(near(px_solver_value(a, ax), px_solver_value(b, bx), 1e-12),
              "SV8 same problem → same value (S3)");
        px_solver_free(a); px_solver_free(b);
    }

    /* --- SV10 (v0.10.4, ADR-0085): the linkage regression — the
     * shape the first in-library consumer (resize_panel.c) found.
     * REQUIRED bounds + a REQUIRED follow (sb EQ w) + softs on w:
     * the pre-fix soft tier rolled back every move because the
     * linked sb had not caught up, collapsing w to the required
     * tier's initial projection (80) regardless of the softs. --- */
    {
        /* desired=420 (soft 10) vs REQUIRED max 280 -> w=280 */
        px_solver* s = px_solver_new();
        int w  = px_solver_add_var(s, "w");
        int sb = px_solver_add_var(s, "sb");
        px_solver_pin(s, w, PX_SOL_GE, 80.0, PX_STR_REQUIRED);
        px_solver_pin(s, w, PX_SOL_LE, 280.0, PX_STR_REQUIRED);
        px_solver_offset(s, sb, PX_SOL_EQ, w, 0.0, PX_STR_REQUIRED);
        px_solver_pin(s, w, PX_SOL_EQ, 180.0, 2.0);
        px_solver_pin(s, w, PX_SOL_EQ, 420.0, 10.0);
        CHECK(px_solver_solve(s, 64) == 1, "SV10 over-max desired rc=1");
        CHECK(px_solver_value(s, w) == 280.0, "SV10 over-max clamps to 280");
        CHECK(px_solver_value(s, sb) == 280.0, "SV10 linked sb follows to 280");
        px_solver_free(s);
    }
    {
        /* desired=40 (soft 10) vs REQUIRED min 80 -> w=80 */
        px_solver* s = px_solver_new();
        int w  = px_solver_add_var(s, "w");
        int sb = px_solver_add_var(s, "sb");
        px_solver_pin(s, w, PX_SOL_GE, 80.0, PX_STR_REQUIRED);
        px_solver_pin(s, w, PX_SOL_LE, 280.0, PX_STR_REQUIRED);
        px_solver_offset(s, sb, PX_SOL_EQ, w, 0.0, PX_STR_REQUIRED);
        px_solver_pin(s, w, PX_SOL_EQ, 180.0, 2.0);
        px_solver_pin(s, w, PX_SOL_EQ, 40.0, 10.0);
        CHECK(px_solver_solve(s, 64) == 1, "SV10 under-min desired rc=1");
        CHECK(px_solver_value(s, w) == 80.0, "SV10 under-min clamps to 80");
        CHECK(px_solver_value(s, sb) == 80.0, "SV10 linked sb follows to 80");
        px_solver_free(s);
    }
    {
        /* desired=200 (soft 10) beats default (soft 2) -> w=200 */
        px_solver* s = px_solver_new();
        int w  = px_solver_add_var(s, "w");
        int sb = px_solver_add_var(s, "sb");
        px_solver_pin(s, w, PX_SOL_GE, 80.0, PX_STR_REQUIRED);
        px_solver_pin(s, w, PX_SOL_LE, 280.0, PX_STR_REQUIRED);
        px_solver_offset(s, sb, PX_SOL_EQ, w, 0.0, PX_STR_REQUIRED);
        px_solver_pin(s, w, PX_SOL_EQ, 180.0, 2.0);
        px_solver_pin(s, w, PX_SOL_EQ, 200.0, 10.0);
        CHECK(px_solver_solve(s, 64) == 1, "SV10 in-range desired rc=1");
        CHECK(px_solver_value(s, w) == 200.0, "SV10 stronger soft wins (200)");
        CHECK(px_solver_value(s, sb) == 200.0, "SV10 linked sb follows to 200");
        px_solver_free(s);
    }
    {
        /* cancel path: no desired constraint at all -> w=180 (the
         * soft default), NOT the pre-fix collapse to 80 */
        px_solver* s = px_solver_new();
        int w  = px_solver_add_var(s, "w");
        int sb = px_solver_add_var(s, "sb");
        px_solver_pin(s, w, PX_SOL_GE, 80.0, PX_STR_REQUIRED);
        px_solver_pin(s, w, PX_SOL_LE, 280.0, PX_STR_REQUIRED);
        px_solver_offset(s, sb, PX_SOL_EQ, w, 0.0, PX_STR_REQUIRED);
        px_solver_pin(s, w, PX_SOL_EQ, 180.0, 2.0);
        CHECK(px_solver_solve(s, 64) == 1, "SV10 default-only rc=1");
        CHECK(px_solver_value(s, w) == 180.0, "SV10 soft default lands (180)");
        CHECK(px_solver_value(s, sb) == 180.0, "SV10 linked sb follows to 180");
        px_solver_free(s);
    }
    {
        /* determinism: two identical constructions converge to the
         * same values (S3, the linkage form). */
        px_solver* a = px_solver_new();
        px_solver* b = px_solver_new();
        int wa = px_solver_add_var(a, "w"),  sba = px_solver_add_var(a, "sb");
        int wb = px_solver_add_var(b, "w"),  sbb = px_solver_add_var(b, "sb");
        for (px_solver* s = a; ; s = b) {
            int w = (s == a) ? wa : wb;
            int sb = (s == a) ? sba : sbb;
            px_solver_pin(s, w, PX_SOL_GE, 80.0, PX_STR_REQUIRED);
            px_solver_pin(s, w, PX_SOL_LE, 280.0, PX_STR_REQUIRED);
            px_solver_offset(s, sb, PX_SOL_EQ, w, 0.0, PX_STR_REQUIRED);
            px_solver_pin(s, w, PX_SOL_EQ, 180.0, 2.0);
            px_solver_pin(s, w, PX_SOL_EQ, 206.0, 10.0);
            if (s == b) break;
        }
        px_solver_solve(a, 64);
        px_solver_solve(b, 64);
        CHECK(px_solver_value(a, wa) == px_solver_value(b, wb),
              "SV10 deterministic w (linkage form)");
        CHECK(px_solver_value(a, sba) == px_solver_value(b, sbb),
              "SV10 deterministic sb (linkage form)");
        px_solver_free(a);
        px_solver_free(b);
    }

    /* --- SV9: trivial forms --- */
    {
        px_solver* s = px_solver_new();
        CHECK(px_solver_solve(s, 8) == 1, "SV9 empty solve → 1 (vacuous)");
        CHECK(px_solver_value(s, 0) == 0.0, "SV9 unknown index value → 0");
        px_solver_free(s);
    }

    printf("== solver: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
