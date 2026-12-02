/*
 * undo.c — Undo/redo via Relation graph (v0.3 undo; v0.9 redo)
 *
 * Per ADR-0002: Relation's necessity is proven by undo-via-graph.
 * Per ADR-0023 (proposed): px_redo closes the intent-as-value
 * round-trip — L4 of the first-principles derivation. The undo
 * half landed in v0.3; the redo half lands here. The round-trip
 * is now a single, tested, in-tree API surface, not a comment
 * sketch the caller must re-implement each time.
 *
 * When a Closure triggers, we snapshot only the Estimates reachable
 * from that Closure via PX_REL_TRIGGERS edges. This is the key
 * differentiator from Solid.js:
 *
 *   - Solid tracks dependencies PER-EFFECT (each effect knows its
 *     own sources). There is no global graph query "which effects
 *     depend on this signal?".
 *   - Planex's Relation is a globally queryable graph. We can ask
 *     "which Estimates does this Closure trigger?" in O(edges).
 *
 * This means Planex can do MINIMAL undo — only snapshot the Estimates
 * that will actually change. Solid must snapshot everything (or
 * maintain a separate dependency index).
 *
 * Implementation:
 *   - Undo stack is a linked list of snapshots (LIFO)
 *   - Redo stack is a parallel linked list of snapshots (LIFO)
 *   - Each snapshot is an array of (estimate*, value, confidence)
 *   - px_undo_record queries the graph for TRIGGERS edges from
 *     the Closure, snapshots those Estimates, AND clears the redo
 *     stack (standard semantics: a new action after undos discards
 *     the redo branch — the user chose a new path)
 *   - px_undo restores the last snapshot AND moves it onto the
 *     redo stack (so it can be redone); it does NOT free it
 *   - px_redo pops the last redo snapshot, re-applies it, AND
 *     pushes it back onto the undo stack — WITHOUT calling
 *     px_undo_record (so the redo itself does not pollute undo
 *     history, and does not require a bound graph at redo time)
 *
 * SAFETY (2026-10 audit fix): Relation edges carry raw void* with no
 * type information, so a TRIGGERS target is not guaranteed to be an
 * Estimate. Every target is validated against the live-estimate
 * registry (px__estimate_is_live, estimate.c) — pointer comparison
 * only, the candidate is never dereferenced — before being cast and
 * snapshotted. Non-Estimate and freed targets are skipped; a
 * snapshot that filtered down to zero entries is not pushed.
 *
 * The undo stack is GLOBAL (not per-graph). This matches the
 * Perception registry pattern — Planex is single-app.
 *
 * Inspired by:
 *   - Redux undo (but Planex uses Relation graph, not action log)
 *   - Sketchpad constraint rollback
 *   - Emacs undo (linear, simple)
 *
 * THREAD SAFETY: This module uses global state (g_undo_stack,
 * g_undo_count, g_undo_enabled). Not thread-safe. Planex is
 * designed as single-threaded single-app. If multi-threading is
 * needed, add a mutex around undo operations.
 */
#define _POSIX_C_SOURCE 200809L
#include "planex/planex.h"
#include <stdlib.h>
#include <string.h>

/* Internal cross-TU seam (house pattern: px__perception_clear_cache in
 * feedback.c). Owned by estimate.c; answers by pointer comparison and
 * never dereferences the candidate. */
extern bool px__estimate_is_live(const void* p);

/* ============================================================
 * Snapshot structure
 * ============================================================ */

typedef struct {
    px_estimate* est;
    double       value;
    double       confidence;
} px_undo_entry;

typedef struct px_undo_snapshot {
    px_undo_entry*            entries;
    int                        count;
    struct px_undo_snapshot*  next;  /* stack: next older snapshot */
} px_undo_snapshot;

/* ============================================================
 * Global undo state
 * ============================================================ */

static px_undo_snapshot* g_undo_stack = NULL;
static int               g_undo_count = 0;
static bool              g_undo_enabled = false;  /* default: off */

/* v0.9 (ADR-0023 proposed): redo stack. px_undo() moves a snapshot
 * here instead of freeing it; px_redo() pops it back. A new
 * px_undo_record (i.e. a new Closure trigger) clears this stack —
 * the standard "new action discards the redo branch" semantics
 * shared by Emacs, Photoshop, and every browser text field.
 *
 * The redo stack holds the SAME px_undo_snapshot type as the undo
 * stack: a snapshot is just (entries, count, next). Reusing the type
 * keeps the two stacks symmetric and the round-trip a pure stack
 * shuttle — no conversion, no separate redo record format. */
static px_undo_snapshot* g_redo_stack = NULL;
static int               g_redo_count = 0;

/* ============================================================
 * API
 * ============================================================ */

void px_undo_set_enabled(bool enabled) {
    g_undo_enabled = enabled;
}

bool px_undo_is_enabled(void) {
    return g_undo_enabled;
}

int px_undo_count(void) {
    return g_undo_count;
}

void px_undo_clear(void) {
    while (g_undo_stack) {
        px_undo_snapshot* s = g_undo_stack;
        g_undo_stack = s->next;
        free(s->entries);
        free(s);
    }
    g_undo_count = 0;
    /* v0.9: redo stack is cleared together — clearing history means
     * clearing both halves of the round-trip. A stale redo branch
     * pointing at Estimates whose values have since moved would be
     * a latent bug source; clear it explicitly. */
    while (g_redo_stack) {
        px_undo_snapshot* s = g_redo_stack;
        g_redo_stack = s->next;
        free(s->entries);
        free(s);
    }
    g_redo_count = 0;
}

/* Internal: free every snapshot on the redo stack and reset the
 * counter. Used by px_undo_record (new action discards redo branch).
 * Kept as a static helper so the "new action clears redo" invariant
 * has exactly one implementation site — if a future caller needs to
 * clear redo, it goes through here, not a duplicated loop. */
static void px__redo_clear(void) {
    while (g_redo_stack) {
        px_undo_snapshot* s = g_redo_stack;
        g_redo_stack = s->next;
        free(s->entries);
        free(s);
    }
    g_redo_count = 0;
}

/* Snapshot Estimates affected by Closure c (via TRIGGERS relation).
 * Queries graph for "c TRIGGERS ?" and snapshots each Estimate found.
 *
 * Note: TRIGGERS edges point from Closure to Estimate (or to anything
 * the Closure affects). We snapshot only px_estimate* targets — other
 * targets (windows, app structs) are skipped.
 *
 * Returns count snapshotted, or -1 on error. */
int px_undo_record(px_graph* g, px_closure* c) {
    if (!g || !c) return -1;

    /* Query: what does c trigger? */
    px_node_list triggered = px_query(g, c, PX_REL_TRIGGERS);
    if (triggered.count == 0) {
        px_node_list_free(&triggered);
        return 0;  /* nothing to snapshot */
    }

    /* Allocate snapshot */
    px_undo_snapshot* snap = (px_undo_snapshot*)calloc(1, sizeof(px_undo_snapshot));
    if (!snap) {
        px_node_list_free(&triggered);
        return -1;
    }

    snap->entries = (px_undo_entry*)calloc(triggered.count, sizeof(px_undo_entry));
    if (!snap->entries) {
        free(snap);
        px_node_list_free(&triggered);
        return -1;
    }

    /* For each triggered node, snapshot it ONLY if it is a live
     * Estimate (registry-checked, undo-safety fix). Type-confused
     * edges (any non-Estimate target) and freed Estimates — the
     * documented dangling-endpoint hazard in relation.c — are
     * skipped rather than blind-cast into UB. NULL entries likewise.
     *
     * Residual limit: an estimate freed and its address immediately
     * reused by a new estimate IS live — snapshotting the new one is
     * memory-safe, see the registry comment in estimate.c. */
    int n = 0;
    for (int i = 0; i < triggered.count; i++) {
        px_estimate* est = (px_estimate*)triggered.items[i];
        if (!est || !px__estimate_is_live(est)) continue;
        snap->entries[n].est        = est;
        snap->entries[n].value      = px_estimate_value(est);
        snap->entries[n].confidence = px_estimate_confidence(est);
        n++;
    }

    if (n == 0) {
        /* Everything filtered out: nothing to undo. Do not push an
         * empty snapshot — px_undo_count() would advertise an undo
         * step that restores nothing. */
        free(snap->entries);
        free(snap);
        px_node_list_free(&triggered);
        return 0;
    }
    snap->count = n;

    /* Push onto stack */
    snap->next = g_undo_stack;
    g_undo_stack = snap;
    g_undo_count++;

    /* v0.9 (ADR-0023 proposed): a new committed action discards the
     * redo branch. Standard semantics: after the user undoes A→B→C
     * back to A, then performs a new action D, the redo path to B
     * and C is gone — the user took a different branch. This is the
     * behavior of every editor and text field; Planex must match it
     * or round-trip tests would have to special-case "redo after a
     * new action" in ways that surprise every user.
     *
     * This clear happens ONLY on a successful push (n > 0), so a
     * no-op trigger (no live Estimate targets) does not silently
     * erase a valid redo branch. */
    px__redo_clear();

    px_node_list_free(&triggered);
    return n;
}

int px_undo(void) {
    if (!g_undo_stack) return 0;

    px_undo_snapshot* snap = g_undo_stack;
    g_undo_stack = snap->next;
    g_undo_count--;

    /* v0.9: BEFORE restoring, snapshot the CURRENT values of the same
     * Estimates into a redo record. Why before: px_estimate_set below
     * overwrites the current value with the snapshot value, so we must
     * capture the pre-restore (post-original-action) value now or lose
     * it. The redo record is the symmetric image of the undo snapshot:
     * undo snapshot holds "value before the action", redo record holds
     * "value before the undo" = "value the action produced".
     *
     * We reuse the px_undo_snapshot type — a snapshot is just
     * (entries, count, next); the direction it travels is a property
     * of which stack it sits on, not of the struct. */
    px_undo_snapshot* redo = (px_undo_snapshot*)calloc(1, sizeof(px_undo_snapshot));
    if (redo) {
        redo->entries = (px_undo_entry*)calloc(snap->count, sizeof(px_undo_entry));
        if (redo->entries) {
            for (int i = 0; i < snap->count; i++) {
                px_estimate* est = snap->entries[i].est;
                if (est && px__estimate_is_live(est)) {
                    redo->entries[i].est        = est;
                    redo->entries[i].value      = px_estimate_value(est);
                    redo->entries[i].confidence = px_estimate_confidence(est);
                    redo->count++;
                }
            }
            if (redo->count > 0) {
                redo->next = g_redo_stack;
                g_redo_stack = redo;
                g_redo_count++;
            } else {
                /* All targets freed since the snapshot — no redo to
                 * record. Drop the empty redo record rather than
                 * advertising a no-op redo step. */
                free(redo->entries);
                free(redo);
            }
        } else {
            free(redo);
        }
    }
    /* If redo allocation failed entirely we proceed anyway: the undo
     * still restores state correctly, only the redo half of the
     * round-trip is lost. Memory-allocation failure is not a
     * correctness regression of the undo itself. */

    /* Restore each entry */
    int restored = 0;
    for (int i = 0; i < snap->count; i++) {
        px_estimate* est = snap->entries[i].est;
        if (est) {
            px_estimate_set(est,
                            snap->entries[i].value,
                            snap->entries[i].confidence);
            restored++;
        }
    }

    free(snap->entries);
    free(snap);
    return restored;
}

int px_redo(void) {
    if (!g_redo_stack) return 0;

    px_undo_snapshot* snap = g_redo_stack;
    g_redo_stack = snap->next;
    g_redo_count--;

    /* Symmetric to px_undo: capture the CURRENT (pre-redo) values
     * into a new undo snapshot, push it back onto the undo stack,
     * THEN restore the redo snapshot's values. This shuttles the
     * snapshot back to the undo stack so a subsequent px_undo() can
     * reverse this redo — the round-trip is closed.
     *
     * Crucially, we do NOT call px_undo_record here. px_undo_record
     * would (a) require a bound graph at redo time, and (b) clear
     * the redo stack — both wrong for redo. The redo snapshot
     * already carries exactly the Estimates it touches (it was
     * built from the undo snapshot's target list), so we replay
     * against that list directly. */
    px_undo_snapshot* undo = (px_undo_snapshot*)calloc(1, sizeof(px_undo_snapshot));
    if (undo) {
        undo->entries = (px_undo_entry*)calloc(snap->count, sizeof(px_undo_entry));
        if (undo->entries) {
            for (int i = 0; i < snap->count; i++) {
                px_estimate* est = snap->entries[i].est;
                if (est && px__estimate_is_live(est)) {
                    undo->entries[i].est        = est;
                    undo->entries[i].value      = px_estimate_value(est);
                    undo->entries[i].confidence = px_estimate_confidence(est);
                    undo->count++;
                }
            }
            if (undo->count > 0) {
                undo->next = g_undo_stack;
                g_undo_stack = undo;
                g_undo_count++;
            } else {
                free(undo->entries);
                free(undo);
            }
        } else {
            free(undo);
        }
    }

    /* Re-apply the redo snapshot's values (the values the original
     * action had produced, which the preceding px_undo reverted). */
    int restored = 0;
    for (int i = 0; i < snap->count; i++) {
        px_estimate* est = snap->entries[i].est;
        if (est) {
            px_estimate_set(est,
                            snap->entries[i].value,
                            snap->entries[i].confidence);
            restored++;
        }
    }

    free(snap->entries);
    free(snap);
    return restored;
}

int px_redo_count(void) {
    return g_redo_count;
}
