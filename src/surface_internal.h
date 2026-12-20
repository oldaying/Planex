/*
 * surface_internal.h — the split surface's shared plumbing.
 *
 * The nine subsystem files (relation.c, estimate.c, closure.c,
 * perception.c, undo.c, feedback.c, interaction.c, hit.c,
 * layout.c — the names planex_surface.c's §1–§9 sections cite as
 * their ports-of origin) each need exactly two things from the
 * old monolith's head: the process-global band factory and the
 * strdup shim. Everything else was section-local statics.
 *
 * The band stays ONE tape per process (single-app single-
 * threaded — the shipping registries' own discipline, unchanged
 * by the split: ADR-0092).
 */
#ifndef PLANEX_SURFACE_INTERNAL_H
#define PLANEX_SURFACE_INTERNAL_H

#include "planex/planex.h"
#include "planex/tape_kernel.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* static inline: an unused definition in a TU is not a warning
 * (the monolith's out-of-line static was — 19 unused-function
 * warnings the moment the header met files that never strdup). */
#ifdef _WIN32
#include <windows.h>
static inline char* px_strdup(const char* s) { return _strdup(s); }
#else
static inline char* px_strdup(const char* s) {
    size_t n = strlen(s) + 1;
    char* p = (char*)malloc(n);
    return p ? (char*)memcpy(p, s, n) : NULL;
}
#endif

/* The surface's own band: the process-global kernel record. One tape
 * for the whole app. Moves append; queries fold; undo walks the
 * cursor back. Initialized lazily so the surface works with zero
 * setup, same as the shipping globals. */
V6Tape* px__band(void);

/* §1 relation's edge-walk face, used by §8's forms scan. Public
 * symbol since the monolith (kept in the 157), internal family
 * declaration — not in planex.h. */
/* §2 estimate's liveness face, used by §5's undo snapshots. Public
 * symbol since the monolith (in the 157), never in planex.h. */
bool px__estimate_is_live(const void* p);

int px__edges_each(px_graph* g, px_rel_kind kind,
                   void (*fn)(void* a, void* b, void* actor, void* user),
                   void* user);

/* §4 perception's internal faces, used across the split files:
 * the cache discipline (feedback.c clears the loop's perception
 * cache each step; hit.c consults the interpretant on AFFORDS)
 * and the interpret-and-discard probe. Declared here because
 * they are internal to the surface family — NOT public API. */
void px__perception_clear_cache(px_perception* p);
bool px__perception_interpret_and_discard(px_perception* p,
                                          void* representamen,
                                          px_actor* actor);

#endif /* PLANEX_SURFACE_INTERNAL_H */
