/*
 * meaning_internal.h — PLANE 2 · MEANING internal faces.
 * (ADR-0094; the plane-2 files' share of the old surface_internal.h.)
 *
 * Plane 2 owns acts → structure: the relation graph, estimate
 * liveness, and every cross-family query that folds committed acts
 * into an answer. Pure functions of the committed prefix — no clock,
 * no I/O, no mutation of the band. Plane-2 files may call plane 1
 * read-only (folds read the band) and nothing in plane 3.
 */
#ifndef PLANEX_MEANING_INTERNAL_H
#define PLANEX_MEANING_INTERNAL_H

#include "planex/planex.h"
#include "planex/tape_kernel.h"

#include <stdbool.h>
/* The single mutation gate's declaration (defined in planex_surface.c);
 * every plane appends audit entries through it - see act_internal.h. */
V6Tape* px__band(void);


/* §1 relation's edge-walk face, used by §8's forms scan and any
 * plane-3 consumer that needs the graph's afford edges. Public
 * symbol since the monolith (kept in the 157), internal family
 * declaration — not in planex.h. PLANE 2's own face. */
int px__edges_each(px_graph* g, px_rel_kind kind,
                   void (*fn)(void* a, void* b, void* actor, void* user),
                   void* user);

/* §2 estimate's liveness face, used by undo's snapshot stacks (undo
 * moved to plane 2 in the v7 correction: its is_live consults and its
 * px_estimate_set replays are now intra-plane, and the band append
 * stays the legal downward seam). PLANE 2's own face. */
bool px__estimate_is_live(const void* p);

/* v7 (ADR-0094): the changed-listener seam — the seam px_estimate_set's
 * old upward call broke. Plane 2 exposes the slot; plane 3 (perception.c)
 * arms it when a perception joins the registry, disarms it when the
 * registry empties. Semantics strictly equal to the old invoke: when
 * no perception exists for the estimate, both are no-ops. */
void  px__estimate_set_changed_listener(void (*fn)(px_estimate*));
void  (*px__estimate_changed_listener(void))(px_estimate*);

#endif /* PLANEX_MEANING_INTERNAL_H */
