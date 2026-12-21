/*
 * surface_internal.h — the split surface's shared plumbing.
 * (ADR-0092; RETIRED as the family's single header by ADR-0094's
 * plane split — kept as a compatibility umbrella: it includes the
 * three plane headers in dependency order, so the family files'
 * #include lines keep working during the relabeling window and the
 * banner-cut diffs stay shallow.)
 *
 * The three planes (ADR-0094): ACT (intent → commitment, the only
 * mutation gate) / MEANING (acts → structure, pure folds) / PRESENT
 * (structure → pixels + input, rebuildable). One-way only: a plane
 * calls its juniors, never its seniors.
 */
#ifndef PLANEX_SURFACE_INTERNAL_H
#define PLANEX_SURFACE_INTERNAL_H

#include "act_internal.h"      /* plane 1: band, px_strdup, undo's glue */
#include "meaning_internal.h"  /* plane 2: edges_each, estimate liveness */
#include "present_internal.h"  /* plane 3: perception cache faces */

#endif /* PLANEX_SURFACE_INTERNAL_H */
