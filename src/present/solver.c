/*
 * solver.c — v0.10.2 (ADR-0083) the strength-weighted linear
 * constraint solver: the foundation layer's math leg.
 *
 * Two tiers, one contract (the ADR-0067 family shape):
 *   REQUIRED — active-projection relaxation until all requireds
 *     hold within EPS (each violated constraint moves x by the
 *     exact zero-shift, in declaration order; infeasible → rc 0
 *     with best-so-far kept — the S5 rule).
 *   SOFT — grouped lexicographic by weight (the Cassowary shape
 *     GTK4 ships for the same problem): weights grouped DESC,
 *     each group Gauss-Seidel-relaxed, and a weaker group's move
 *     is applied only if it re-violates nothing already satisfied
 *     (tentative apply → check → revert). NOT a weighted average —
 *     a blend lands between the preferences, satisfying no one
 *     (the SV6 lesson).
 */
#include "planex/solver.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

#define PX_MAX_VARS      64
#define PX_MAX_CONS      256
#define EPS              1e-9

typedef struct {
    /* doubles first, shorts after — zero padding (the clang
     * optin.performance.Padding finding on 1121ccd; reordering the
     * declaration is the whole fix, no behavior change). */
    double a;
    double b;
    double c;
    double strength;   /* PX_STR_REQUIRED or a soft weight >= 1 */
    int    x;
    int    y;
    px_rel rel;
    int    order;      /* declaration order — the S3 tiebreak */
} con;

struct px_solver {
    char   name[PX_MAX_VARS][32];
    double val[PX_MAX_VARS];
    int    nvars;
    con    cs[PX_MAX_CONS];
    int    ncons;
};

px_solver* px_solver_new(void) {
    return (px_solver*)calloc(1, sizeof(px_solver));
}

void px_solver_free(px_solver* s) { free(s); }

int px_solver_add_var(px_solver* s, const char* name) {
    if (!s || !name || !name[0]) return -1;
    if (s->nvars >= PX_MAX_VARS) return -1;
    if (px_solver_var(s, name) >= 0) return -1;
    int i = s->nvars++;
    snprintf(s->name[i], sizeof(s->name[i]), "%s", name);
    s->val[i] = 0.0;
    return i;
}

int px_solver_var(px_solver* s, const char* name) {
    if (!s || !name) return -1;
    for (int i = 0; i < s->nvars; i++)
        if (strcmp(s->name[i], name) == 0) return i;
    return -1;
}

int px_solver_var_count(px_solver* s) { return s ? s->nvars : 0; }
int px_solver_constraint_count(px_solver* s) { return s ? s->ncons : 0; }

int px_solver_constrain(px_solver* s,
                        double a, int x, px_rel rel,
                        double b, int y, double c,
                        double strength) {
    if (!s) return -1;
    if (x < 0 || x >= s->nvars) return -1;
    if (y < -1 || y >= s->nvars) return -1;
    if (!(a == a) || !(b == b) || !(c == c)) return -1;   /* NaN */
    if (strength != PX_STR_REQUIRED && strength < 1.0) return -1;
    if (s->ncons >= PX_MAX_CONS) return -1;
    con* k = &s->cs[s->ncons++];
    k->a = a; k->x = x; k->rel = rel;
    if (y == -1) { k->b = 0.0; k->y = x; }   /* pin form: y self, b*0 */
    else         { k->b = b;  k->y = y; }
    k->c = c;
    k->strength = strength;
    k->order = s->ncons - 1;
    return 0;
}

int px_solver_pin(px_solver* s, int x, px_rel rel, double c, double strength) {
    return px_solver_constrain(s, 1.0, x, rel, 0.0, -1, c, strength);
}

int px_solver_offset(px_solver* s, int x, px_rel rel, int y, double k,
                     double strength) {
    return px_solver_constrain(s, 1.0, x, rel, 1.0, y, k, strength);
}

/* a*x - (b*y + c) */
static double raw_residual(const con* k, const double* v) {
    return k->a * v[k->x] - (k->b * v[k->y] + k->c);
}

/* shift to add to x for zero residual (0 if a==0) */
static double zero_shift(const con* k, const double* v) {
    if (k->a == 0.0) return 0.0;
    return -raw_residual(k, v) / k->a;
}

static int violated(const con* k, const double* v) {
    double r = raw_residual(k, v);
    if (k->rel == PX_SOL_LE) return r > EPS;
    if (k->rel == PX_SOL_GE) return r < -EPS;
    return (r > EPS || r < -EPS);   /* EQ */
}

/* Sweep order: REQUIRED first (declaration order), then weights
 * DESC, ties by declaration order. S3 determinism. */
static int sweep_cmp(const void* pa, const void* pb) {
    const con* a = (const con*)pa; const con* b = (const con*)pb;
    int ra = (a->strength == PX_STR_REQUIRED) ? 0 : 1;
    int rb = (b->strength == PX_STR_REQUIRED) ? 0 : 1;
    if (ra != rb) return ra - rb;
    if (ra == 0) return a->order - b->order;
    if (a->strength != b->strength)
        return (a->strength > b->strength) ? -1 : 1;
    return a->order - b->order;
}

int px_solver_solve(px_solver* s, int budget_steps) {
    if (!s) return 0;
    if (budget_steps < 1) budget_steps = 1;

    con order[PX_MAX_CONS];
    int n = s->ncons;
    memcpy(order, s->cs, sizeof(con) * (size_t)n);
    qsort(order, (size_t)n, sizeof(con), sweep_cmp);

    /* ---- REQUIRED tier: projection to exact/bound ---- */
    for (int step = 0; step < budget_steps; step++) {
        int all_ok = 1;
        for (int ci = 0; ci < n; ci++) {
            if (order[ci].strength != PX_STR_REQUIRED) continue;
            if (violated(&order[ci], s->val))
                s->val[order[ci].x] += zero_shift(&order[ci], s->val);
        }
        for (int ci = 0; ci < n; ci++) {
            if (order[ci].strength != PX_STR_REQUIRED) continue;
            if (violated(&order[ci], s->val)) { all_ok = 0; break; }
        }
        if (all_ok) break;
    }
    for (int ci = 0; ci < n; ci++) {
        if (order[ci].strength != PX_STR_REQUIRED) continue;
        if (violated(&order[ci], s->val))
            return 0;   /* infeasible: rc 0, best-so-far kept (S5) */
    }

    /* ---- SOFT tier: grouped lexicographic by weight ----
     *
     * v0.10.4 (ADR-0085): the linkage fix. The pre-fix form rolled
     * back any soft move whose tentative apply left an outside-the-
     * group constraint violated — but a REQUIRED linkage (sb EQ w)
     * needs a follow-up required sweep to carry the linked variable
     * along, or the soft move is permanently blocked and everything
     * collapses to the required tier's initial projection (found by
     * the first in-library consumer: resize_panel.c's declared
     * bounds + follow + desired shape). The fix: apply the move,
     * run ONE bounded repair sweep of the requireds, THEN judge the
     * outside-group violations; if any remain, restore the whole
     * value vector from a snapshot (the linkage may have moved more
     * than the one variable). No-progress groups exit early. */
    double snap[PX_MAX_VARS];
    int wi = 0;
    long total_steps = 0;
    while (wi < n && total_steps < budget_steps) {
        if (order[wi].strength == PX_STR_REQUIRED) { wi++; continue; }
        double gw = order[wi].strength;
        int wj = wi;
        while (wj < n && order[wj].strength == gw) wj++;

        int moved = 1;
        while (moved && total_steps < budget_steps) {
            moved = 0;
            total_steps++;
            for (int ci = wi; ci < wj; ci++) {
                con* k = &order[ci];
                if (!violated(k, s->val) || k->a == 0.0) continue;
                double d = zero_shift(k, s->val);
                if (d == 0.0) continue;
                memcpy(snap, s->val, sizeof(double) * (size_t)s->nvars);
                s->val[k->x] += d;
                /* Carry the linked variables along before judging:
                 * one bounded repair sweep of the requireds (the
                 * same projection pass the required tier ran). */
                int repaired = 1;
                for (int rep = 0; rep < 2 && repaired; rep++) {
                    repaired = 0;
                    for (int pj = 0; pj < n; pj++) {
                        if (order[pj].strength != PX_STR_REQUIRED) continue;
                        if (violated(&order[pj], s->val)) {
                            s->val[order[pj].x] += zero_shift(&order[pj], s->val);
                            repaired = 1;
                        }
                    }
                }
                /* Protection: a move may not leave a violation in
                 * anything OUTSIDE this weight group (requireds and
                 * stronger groups were all satisfied a moment ago;
                 * after the repair sweep any remaining one is real).
                 * Stronger groups [0, wi) and requireds are both in
                 * the protected window. */
                int ok = 1;
                for (int pj = 0; pj < wj && ok; pj++) {
                    if (pj >= wi && pj < wj) continue;  /* same group */
                    if (violated(&order[pj], s->val)) ok = 0;
                }
                if (!ok)
                    memcpy(s->val, snap, sizeof(double) * (size_t)s->nvars);
                else
                    moved = 1;
            }
        }
        wi = wj;
    }
    return 1;
}

double px_solver_value(px_solver* s, int x) {
    if (!s || x < 0 || x >= s->nvars) return 0.0;
    return s->val[x];
}
