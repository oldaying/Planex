/* layout.c — split out of planex_surface.c (ADR-0092); PLANE 3 · PRESENT: this file owns structure → pixels/input — derived, rebuildable, the only plane that talks to the OS
 * (ADR-0094). The section banner below is the monolith's
 * port-of-origin citation, carried over verbatim. */
#include "present_internal.h"    /* plane 3 (ADR-0094) */

/* ============================================================
 * §9 Layout — ports src/layout.c (gate 9's L1–L4 lockstep).
 * ============================================================ */

#define PX_LAYOUT_PADDING   8
#define PX_LAYOUT_LINE_H     24
#define PX_LAYOUT_GAP         4

void px_layout_compute(px_graph* graph, void* node,
                        int container_x, int container_y,
                        int container_w, int container_h,
                        px_rect* out_rect) {
    if (!graph || !node || !out_rect) return;

    out_rect->x = (float)(container_x + PX_LAYOUT_PADDING);
    out_rect->y = (float)(container_y + PX_LAYOUT_PADDING);
    out_rect->w = (float)(container_w - 2 * PX_LAYOUT_PADDING);
    out_rect->h = (float)(container_h - 2 * PX_LAYOUT_PADDING);

    px_node_list children = px_query(graph, node, PX_REL_CONTAINS);
    if (children.count == 0) {
        px_node_list_free(&children);
        return;
    }

    bool horizontal = false;
    if (children.count >= 2) {
        if (px_has_relation(graph, children.items[0], PX_REL_BESIDE,
                            children.items[1])) {
            horizontal = true;
        }
    }

    if (horizontal) {
        int child_w = ((int)out_rect->w -
                      (children.count - 1) * PX_LAYOUT_GAP) / children.count;
        int child_h = (int)out_rect->h;
        for (int i = 0; i < children.count; i++) {
            int cx = (int)out_rect->x + i * (child_w + PX_LAYOUT_GAP);
            int cy = (int)out_rect->y;
            (void)cx; (void)cy; (void)child_w; (void)child_h;
        }
    } else {
        int child_y = (int)out_rect->y;
        for (int i = 0; i < children.count; i++) {
            child_y += PX_LAYOUT_LINE_H + PX_LAYOUT_GAP;
        }
    }

    px_node_list_free(&children);
}

px_rect px_layout_beside(px_rect prev_rect, int width, int gap) {
    px_rect r;
    r.x = prev_rect.x + prev_rect.w + (float)gap;
    r.y = prev_rect.y;
    r.w = (float)width;
    r.h = prev_rect.h;
    return r;
}

px_rect px_layout_below(px_rect prev_rect, int height, int gap) {
    px_rect r;
    r.x = prev_rect.x;
    r.y = prev_rect.y + prev_rect.h + (float)gap;
    r.w = prev_rect.w;
    r.h = (float)height;
    return r;
}

px_rect px_layout_center(px_rect container, int w, int h) {
    px_rect r;
    r.x = container.x + (container.w - (float)w) / 2.0f;
    r.y = container.y + (container.h - (float)h) / 2.0f;
    r.w = (float)w;
    r.h = (float)h;
    return r;
}

/* ============================================================
 * Budgeted relaxation solver (v0.10, ADR-0067) — the C6 leg
 * promoted to the public surface. Two-tier model: HARD relation
 * invariants (adjacent separation, children-in-parents) are CHECKED
 * never relaxed; overlap resolution is the SOFT tier relaxed under
 * a step budget. Same discipline as tests/tape_c6.h's c6_solve (the
 * battery's S1-S5 assertions are the contract), generalized to the
 * public px_rect float geometry: the int box there maps 1:1 to this
 * float form.
 * ============================================================ */

static int pxl_overlap(const px_rect* a, const px_rect* b) {
    return !(a->x + a->w + 1.0f <= b->x || b->x + b->w + 1.0f <= a->x ||
             a->y + a->h + 1.0f <= b->y || b->y + b->h + 1.0f <= a->y);
}

static int pxl_inside(const px_rect* child, const px_rect* parent) {
    return child->x >= parent->x - 1.0f && child->y >= parent->y - 1.0f &&
           child->x + child->w <= parent->x + parent->w + 1.0f &&
           child->y + child->h <= parent->y + parent->h + 1.0f;
}

/* Hard tier: the relation invariant check (S1 — assertion, not
 * solving; O(n²) structural check). */
static int pxl_rel_invariant(const px_layout_box* b, int n) {
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            if (b[i].parent == j) {
                if (!pxl_inside(&b[i].box, &b[j].box)) return 0;
            } else if (b[j].parent == i) {
                if (!pxl_inside(&b[j].box, &b[i].box)) return 0;
            } else if (pxl_overlap(&b[i].box, &b[j].box)) {
                return 0;
            }
        }
    return 1;
}

int px_layout_solve(px_layout_box* b, int n, int budget_steps) {
    if (!b || n <= 0) return 0;
    if (budget_steps < 1) budget_steps = 1;

    /* Deterministic fixed-order passes (the S3 fold contract):
     * same input + same budget = same output. */
    for (int s = 0; s < budget_steps; s++) {
        int viol = 0;
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) {
                if (b[i].parent == j || b[j].parent == i) continue;
                if (pxl_overlap(&b[i].box, &b[j].box)) viol++;
            }
        if (viol == 0) break;              /* converged (S2) */

        /* Soft tier: one separation step per overlapping pair —
         * the cheaper relaxation, applied in index order. The
         * left box of each pair moves left by one separation
         * width; the C6 lineage's fixed-step discipline. */
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++) {
                if (b[i].parent == j || b[j].parent == i) continue;
                if (pxl_overlap(&b[i].box, &b[j].box)) {
                    b[i].box.x -= 1.0f;   /* one separation step */
                }
            }
    }

    /* S5: degrade-don't-delay — return the best-so-far arrangement;
     * the hard tier is the truth check on what we return. */
    return pxl_rel_invariant(b, n);
}

/* ============================================================
 * §10 px_now_ms — the time function (gate 1's byte-equal easing
 * reads it; identical implementation, both surfaces).
 * ============================================================ */

#ifdef _WIN32
double px_now_ms(void) {
    static LARGE_INTEGER freq = {0};
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    LARGE_INTEGER count;
    QueryPerformanceCounter(&count);
    return (double)count.QuadPart / (double)freq.QuadPart * 1000.0;
}
#else
#include <time.h>
double px_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1.0e6;
}
#endif
