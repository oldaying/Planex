/*
 * solver.h — v0.10.2 (ADR-0083) the strength-weighted linear
 * constraint solver: the foundation layer's math leg.
 *
 * ADR-0067 promoted the budgeted relaxation fixer (px_layout_solve,
 * undeclared-collision repair). Its NOT-list registered what THIS
 * module is: declared linear-arithmetic constraints with strengths
 * — the domain GTK4 answers with a built-in solver kept private to
 * the library (GtkConstraintLayout). Same shape here: this header
 * is the consumer face; the algorithm underneath (a budgeted
 * Gauss-Seidel relaxation, REQUIRED tier exact via elimination) is
 * an implementation detail, honestly NOT incremental simplex — the
 * full Cassowary form is the registered successor question.
 *
 * Usage:
 *   px_solver* s = px_solver_new();
 *   int w = px_solver_add_var(s, "width");
 *   px_solver_pin(s, w, PX_SOL_GE, 40, PX_STR_REQUIRED);
 *   px_solver_pin(s, w, PX_SOL_LE, 200, PX_STR_REQUIRED);
 *   px_solver_offset(s, w, PX_SOL_EQ, px_solver_add_var(s,"tw"), 0, 100.0);
 *   px_solver_solve(s, 64);   // 1 = converged
 *   double v = px_solver_value(s, w);
 */
#ifndef PLANEX_SOLVER_H
#define PLANEX_SOLVER_H

#ifdef __cplusplus
extern "C" {
#endif

/* Relations: a*x REL b*y + c */
typedef enum {
    PX_SOL_LE = 0,   /* a*x <= b*y + c */
    PX_SOL_GE,       /* a*x >= b*y + c */
    PX_SOL_EQ        /* a*x == b*y + c */
} px_rel;

/* Strengths. PX_STR_REQUIRED is the hard tier: unsatisfiable
 * requireds fail the whole solve (rc 0, best-so-far kept — the S5
 * rule). Soft weights are >= 1 doubles; on conflict the larger
 * weight wins (lexicographic by numeric magnitude, ties broken by
 * declaration order — deterministic, the S3 rule). */
#define PX_STR_REQUIRED (-1.0)

typedef struct px_solver px_solver;

/* Lifecycle */
px_solver* px_solver_new(void);
void       px_solver_free(px_solver* s);

/* Variables: named, index-referenced. add returns the index (or -1
 * if the name already exists / s is NULL). lookup returns the index
 * or -1 if absent. */
int  px_solver_add_var(px_solver* s, const char* name);
int  px_solver_var(px_solver* s, const char* name);

/* The general form: a*x REL b*y + c, with a strength (REQUIRED or
 * a soft weight >= 1). Returns 0 on accept, -1 on bad args
 * (unknown var index, a/b both zero, NaN). */
int  px_solver_constrain(px_solver* s,
                         double a, int x, px_rel rel,
                         double b, int y, double c,
                         double strength);

/* Convenience forms (all expressible via the general one; kept for
 * the common GTK-style declarations):
 *   pin:    x REL c                 (a*x REL 0*y + c)
 *   offset: x REL y + k             (1*x REL 1*y + k)
 */
int  px_solver_pin(px_solver* s, int x, px_rel rel, double c, double strength);
int  px_solver_offset(px_solver* s, int x, px_rel rel, int y, double k,
                      double strength);

/* Solve. rc 1 = converged: every REQUIRED satisfied within 1e-9 and
 * no single-variable move inside required slack improves the
 * weighted soft total. rc 0 = budget exhausted OR required tier
 * infeasible; values are best-so-far, never deferred (S5).
 * budget_steps < 1 clamps to 1. Deterministic (fixed sweep order:
 * weight desc, then declaration order — S3). */
int  px_solver_solve(px_solver* s, int budget_steps);

/* The best-so-far value of a variable (valid after solve; before
 * any solve it is 0 — the honest initial point). Unknown index
 * returns 0 and sets nothing (a soft guard, not a crash). */
double px_solver_value(px_solver* s, int x);

/* Introspection: counts (for tests and the a11y/debug surface). */
int  px_solver_var_count(px_solver* s);
int  px_solver_constraint_count(px_solver* s);

#ifdef __cplusplus
}
#endif
#endif /* PLANEX_SOLVER_H */
