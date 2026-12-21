/*
 * act_internal.h — PLANE 1 · ACT (the gulf of execution) internal faces.
 * (ADR-0094, the three-plane architecture; the plane-1 files' share of
 * what surface_internal.h carried before the split.)
 *
 * Plane 1 owns intent → commitment: the band, its cursor, undo's
 * snapshot stacks, and the intent-compilation compilers. It is the
 * only plane that may MUTATE anything: every state change in the
 * library is an act committed here. Plane-1 files may call plane-2
 * faces (undo consults estimate liveness before restoring) and
 * nothing in plane 3.
 */
#ifndef PLANEX_ACT_INTERNAL_H
#define PLANEX_ACT_INTERNAL_H

#include "planex/planex.h"
#include "planex/tape_kernel.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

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

/*
 * The band face is shared, not plane-1-private: every plane appends
 * its audit entries THROUGH the gate (loop.step from plane 3,
 * interaction.phase from plane 1) — the append IS the one-way
 * discipline's enforcement point, not a violation of it. Junior
 * planes get the declaration via surface_internal.h's umbrella or
 * by including this header directly; the mutation gate stays
 * single (nothing else in the library writes the band).
 */
V6Tape* px__band(void);

#endif /* PLANEX_ACT_INTERNAL_H */
