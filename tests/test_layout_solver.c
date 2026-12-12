/*
 * test_layout_solver.c — v0.10 (ADR-0067) public px_layout_solve suite
 *
 * The C6 battery's S1-S5 contract, now asserted against the PUBLIC
 * surface (px_layout_box/px_layout_solve), not just the battery's
 * private copy: converge-within-budget, hard-tier violation
 * reporting, budget-dial degradation (S5: cheaper budget = lower
 * fidelity, never deferred), determinism (S3: same input + same
 * budget = same output), parent-nest arm, and degenerate guards.
 */
#include "planex/planex.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond, name) do { \
    if (cond) printf("  PASS %s\n", name); \
    else { printf("  FAIL %s\n", name); failures++; } \
} while (0)

static px_layout_box mk(float x, float y, float w, float h, int parent) {
    px_layout_box b;
    b.box = px_rect_make(x, y, w, h);
    b.parent = parent;
    return b;
}

int main(void) {
    printf("== layout solver surface (v0.10, ADR-0067) ==\n");

    /* --- guards --- */
    CHECK(px_layout_solve(NULL, 4, 10) == 0, "NULL boxes rc=0");
    {
        px_layout_box one = mk(0, 0, 10, 10, -1);
        CHECK(px_layout_solve(&one, 0, 10) == 0, "n=0 rc=0");
        CHECK(px_layout_solve(&one, 1, 10) == 1, "single box converges rc=1");
    }

    /* --- S2: overlapping pair resolves within budget --- */
    {
        px_layout_box b[2];
        b[0] = mk(0, 0, 40, 28, -1);
        b[1] = mk(20, 0, 40, 28, -1);    /* overlaps b0 by 20px */
        int rc = px_layout_solve(b, 2, 100);
        CHECK(rc == 1, "overlap pair converges");
        CHECK(!((b[0].box.x + b[0].box.w + 1.0f <= b[1].box.x) == 0 &&
                (b[1].box.x + b[1].box.w + 1.0f <= b[0].box.x) == 0),
              "post-solve separation holds");
    }

    /* --- S5: budget dial — 1-step budget on the same 20px overlap
     *     degrades honestly (rc=0, best-so-far delivered, not
     *     deferred), 100-step budget converges --- */
    {
        px_layout_box cheap[2], rich[2];
        cheap[0] = mk(0, 0, 40, 28, -1);
        cheap[1] = mk(20, 0, 40, 28, -1);
        rich[0]  = cheap[0];
        rich[1]  = cheap[1];
        int rc_cheap = px_layout_solve(cheap, 2, 1);
        int rc_rich  = px_layout_solve(rich, 2, 100);
        CHECK(rc_cheap == 0, "1-step budget: honest not-converged");
        CHECK(rc_rich  == 1, "100-step budget: converged");
        CHECK(cheap[0].box.x != rich[0].box.x,
              "cheaper budget = lower fidelity (S5 observable)");
    }

    /* --- S3: determinism — same input, same budget, same output --- */
    {
        px_layout_box a[3], c[3];
        for (int i = 0; i < 3; i++) {
            a[i] = mk((float)(i * 10), 0, 40, 28, -1);
            c[i] = a[i];
        }
        px_layout_solve(a, 3, 50);
        px_layout_solve(c, 3, 50);
        int same = 1;
        for (int i = 0; i < 3; i++)
            if (memcmp(&a[i].box, &c[i].box, sizeof(px_rect)) != 0) same = 0;
        CHECK(same, "deterministic fold (S3)");
    }

    /* --- hard tier: nest arm — child in parent passes untouched --- */
    {
        px_layout_box b[2];
        b[0] = mk(0, 0, 100, 100, -1);   /* parent */
        b[1] = mk(10, 10, 40, 28, 0);    /* child of 0, inside */
        int rc = px_layout_solve(b, 2, 10);
        CHECK(rc == 1, "nested child: converged without separation");
        CHECK(b[1].box.x == 10.0f, "child position untouched (nest exempt)");
    }

    /* --- hard tier violation: child OUTSIDE parent is reported,
     *     not silently relaxed --- */
    {
        px_layout_box b[2];
        b[0] = mk(0, 0, 50, 50, -1);
        b[1] = mk(80, 80, 20, 20, 0);   /* child of 0 but outside */
        int rc = px_layout_solve(b, 2, 50);
        CHECK(rc == 0, "child-outside-parent: rc=0 (hard tier honest)");
    }

    /* --- row of 8 overlapping boxes converges (grid-like load) --- */
    {
        px_layout_box b[8];
        for (int i = 0; i < 8; i++)
            b[i] = mk((float)(i * 5), (float)((i / 4) * 5), 20, 12, -1);
        int rc = px_layout_solve(b, 8, 500);
        CHECK(rc == 1, "8-box cluster converges within 500 steps");
    }

    printf("== layout solver: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
