/*
 * present_internal.h — PLANE 3 · PRESENT internal faces.
 * (ADR-0094; the plane-3 files' share of the old surface_internal.h.)
 *
 * Plane 3 owns structure → pixels and input: perception's caches,
 * the loop's step discipline, hit-testing's interpretant probe, the
 * backends. The only plane allowed to talk to the OS. Everything
 * here is derived and rebuildable: any plane-3 artifact can be
 * discarded and reconstructed from planes 1+2 without observable
 * difference (ADR-0094 Decision rule 4). Plane-3 files may call
 * planes 1+2 read-only; they never mutate the band.
 */
#ifndef PLANEX_PRESENT_INTERNAL_H
#define PLANEX_PRESENT_INTERNAL_H

#include "planex/planex.h"
#include "planex/tape_kernel.h"

#include <stdbool.h>
/* The single mutation gate's declaration (defined in planex_surface.c);
 * every plane appends audit entries through it - see act_internal.h. */
PXTape* px__band(void);


/* §4 perception's internal faces, used across the plane-3 files:
 * the cache discipline (feedback.c clears the loop's perception
 * cache each step; hit.c consults the interpretant on AFFORDS)
 * and the interpret-and-discard probe. Internal to the surface
 * family — NOT public API. PLANE 3's own faces. */
void px__perception_clear_cache(px_perception* p);
bool px__perception_interpret_and_discard(px_perception* p,
                                          void* representamen,
                                          px_actor* actor);

#endif /* PLANEX_PRESENT_INTERNAL_H */
