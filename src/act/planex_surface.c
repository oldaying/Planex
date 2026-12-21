/*
 * planex_surface.c — the split surface's glue file (ADR-0092).
 *
 * The monolith (2891 lines, ADR-0055's v6-backed public surface)
 * is gone: its nine §-sections live as the family files their own
 * banners cite as ports-of-origin — relation.c, estimate.c,
 * closure.c, perception.c, undo.c, feedback.c, interaction.c,
 * hit.c, layout.c — each carrying its section banner verbatim.
 * What remains here is the one thing the family shares that no
 * subsystem may own: the process-global band. One tape per
 * process (single-app single-threaded — the shipping registries'
 * own discipline); moves append, queries fold, undo walks the
 * cursor back; initialized lazily so the surface works with zero
 * setup, same as the shipping globals.
 *
 * The band discipline contract and the observable-parity design
 * notes live in git history (the monolith's head, pre-ADR-0092)
 * and in ADR-0055/ADR-0092.
 */
#define _POSIX_C_SOURCE 200809L

#include "surface_internal.h"

static V6Tape g_band;
static bool   g_band_up = false;

V6Tape* px__band(void) {
    if (!g_band_up) {
        v6_tape_init(&g_band, "planex_surface", NULL);
        g_band_up = true;
    }
    return &g_band;
}

/* Surface teardown (tests/examples run to process exit; the checker
 * tools and CI never need this, but a clean exit path exists). */
void px__surface_shutdown(void);
void px__surface_shutdown(void) {
    if (g_band_up) {
        v6_tape_free(&g_band);
        g_band_up = false;
    }
}
