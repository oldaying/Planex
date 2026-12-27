/* undo.c — split out of planex_surface.c (ADR-0092); PLANE 2 · MEANING (moved from plane 1 in the v7 correction): undo decides which changes commit — its is_live consults and px_estimate_set replays are intra-plane, and the band append stays the legal downward seam
 * (ADR-0094). The section banner below is the monolith's
 * port-of-origin citation, carried over verbatim. */
#include "act_internal.h"      /* the band gate only (v7) */
#include "meaning_internal.h"  /* undo consults estimate liveness */
#include <stdlib.h>
#include <stdio.h>

/* ============================================================
 * §5 Undo/redo — ports src/undo.c (gate 2's 10,000-op lockstep;
 * the lawful branch-clearing divergence registered by the stratum:
 * undo-as-cursor on the band vs the shipping stack. The
 * OBSERVABLE: px_undo_count / px_redo_count / restored values /
 * the branch-clearing discipline — reproduced exactly.
 *
 * M2 UNIFICATION (ADR-0095 Leg A): the snapshot mechanism is now
 * ANCHORED to the band cursor — each snapshot records the band
 * position it was taken at; undo/redo walk the band cursor between
 * anchors, restoring the recorded values. One truth source (the
 * band), two views (the value snapshots the surface contract
 * promises, the cursor motion the band's own laws freeze). The
 * observable contract (counts, values, branch-clearing) is
 * byte-identical to the stack era — the redo suites re-verify.
 * ============================================================ */

typedef struct {
    px_estimate* est;
    double       value;
    double       confidence;
} px_undo_entry;

typedef struct px_undo_snapshot {
    px_undo_entry*            entries;
    int                        count;
    Seq                        band_pos;   /* M2: the band cursor anchor */
    struct px_undo_snapshot*  next;
} px_undo_snapshot;

static px_undo_snapshot* g_undo_stack = NULL;
static int               g_undo_count = 0;
static px_undo_snapshot* g_redo_stack = NULL;
static int               g_redo_count = 0;
static bool              g_undo_enabled = false;

void px_undo_set_enabled(bool enabled) {
    g_undo_enabled = enabled;
}

bool px_undo_is_enabled(void) {
    return g_undo_enabled;
}

int px_undo_count(void) {
    return g_undo_count;
}

int px_redo_count(void) {
    return g_redo_count;
}

void px_undo_clear(void) {
    while (g_undo_stack) {
        px_undo_snapshot* s = g_undo_stack;
        g_undo_stack = s->next;
        free(s->entries);
        free(s);
    }
    g_undo_count = 0;
    while (g_redo_stack) {
        px_undo_snapshot* s = g_redo_stack;
        g_redo_stack = s->next;
        free(s->entries);
        free(s);
    }
    g_redo_count = 0;
}

void px_redo_clear(void) {
    while (g_redo_stack) {
        px_undo_snapshot* s = g_redo_stack;
        g_redo_stack = s->next;
        free(s->entries);
        free(s);
    }
    g_redo_count = 0;
}

static px_undo_snapshot* capture_entries_current(const px_undo_snapshot* snap) {
    if (!snap || snap->count <= 0) return NULL;

    px_undo_snapshot* cur = (px_undo_snapshot*)calloc(1, sizeof(px_undo_snapshot));
    if (!cur) return NULL;
    cur->entries = (px_undo_entry*)calloc((size_t)snap->count, sizeof(px_undo_entry));
    if (!cur->entries) {
        free(cur);
        return NULL;
    }

    int n = 0;
    for (int i = 0; i < snap->count; i++) {
        px_estimate* est = snap->entries[i].est;
        if (!est || !px__estimate_is_live(est)) continue;
        cur->entries[n].est        = est;
        cur->entries[n].value      = px_estimate_value(est);
        cur->entries[n].confidence = px_estimate_confidence(est);
        n++;
    }

    if (n == 0) {
        free(cur->entries);
        free(cur);
        return NULL;
    }
    cur->count = n;
    return cur;
}

int px_undo_record(px_graph* g, px_closure* c) {
    if (!g || !c) return -1;

    px_node_list triggered = px_query(g, c, PX_REL_TRIGGERS);
    if (triggered.count == 0) {
        px_node_list_free(&triggered);
        return 0;
    }

    px_undo_snapshot* snap = (px_undo_snapshot*)calloc(1, sizeof(px_undo_snapshot));
    if (!snap) {
        px_node_list_free(&triggered);
        return -1;
    }

    snap->entries = (px_undo_entry*)calloc((size_t)triggered.count, sizeof(px_undo_entry));
    if (!snap->entries) {
        free(snap);
        px_node_list_free(&triggered);
        return -1;
    }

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
        free(snap->entries);
        free(snap);
        px_node_list_free(&triggered);
        return 0;
    }
    snap->count = n;

    /* THE BAND RECORD: the snapshot is a move (the undo cursor's
     * anchor on the band — undo walks back to THIS entry). */
    {
        char payload[48];
        snprintf(payload, sizeof payload, "{\"snapshotted\":%d}", n);
        px_tape_append(px__band(), "undo.record", payload, NULL,
                       0, PX_TAPE_ACTOR_HUMAN);
    }

    /* M2 (ADR-0095): the snapshot anchors at the band cursor AFTER the
     * record entry lands — the position px_undo() will walk back to.
     * The anchor is what makes the band the single truth source: the
     * stacks below are caches of values at anchors, not a second
     * history. */
    snap->band_pos = px_tape_head(px__band());

    snap->next = g_undo_stack;
    g_undo_stack = snap;
    g_undo_count++;

    /* Linear history: a new record invalidates the redo branch. */
    while (g_redo_stack) {
        px_undo_snapshot* s = g_redo_stack;
        g_redo_stack = s->next;
        free(s->entries);
        free(s);
    }
    g_redo_count = 0;

    px_node_list_free(&triggered);
    return n;
}

/* v7 quality pass: px_undo/px_redo were 34-line mirrors (capture →
 * push opposite stack → replay live entries → free). One shared
 * apply_snapshot carries the four steps; the two public functions
 * keep their own band record ("undo.step" / "redo.step" — distinct
 * moves) and their own stacks. Behavior byte-identical: the 41
 * suites' redo 8/8 and undo paths re-verify. */
static int apply_snapshot(px_undo_snapshot* snap,
                          px_undo_snapshot** opposite,
                          int* opposite_count) {
    px_undo_snapshot* mirror = capture_entries_current(snap);
    if (mirror) {
        /* M2 (ADR-0095 Leg A): the mirror anchor is where the cursor
         * sits NOW — the position the opposite walk departs from. */
        mirror->band_pos = px_tape_head(px__band());
        mirror->next = *opposite;
        *opposite = mirror;
        (*opposite_count)++;
    }

    int restored = 0;
    for (int i = 0; i < snap->count; i++) {
        px_estimate* est = snap->entries[i].est;
        if (est && px__estimate_is_live(est)) {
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

/* M2 (ADR-0095 Leg A): the band cursor SEEK — undo/redo now move the
 * tape's own "now" to the snapshot's anchor, using the tape's seek
 * contract (never a future seek; anchor <= head always). The cursor
 * motion and the value replay read ONE history — the band. This is
 * the unification the redesign promised: the snapshot stacks are
 * value caches at band positions, not a second truth. */
static void seek_band_to_anchor(Seq anchor)
{
    PXTape *band = px__band();
    if (anchor > 0 && anchor <= px_tape_head(band))
        px_tape_seek(band, anchor);
}

int px_undo(void) {
    if (!g_undo_stack) return 0;

    px_undo_snapshot* snap = g_undo_stack;
    g_undo_stack = snap->next;
    g_undo_count--;

    /* THE BAND RECORD: the cursor walks back — a move. */
    px_tape_append(px__band(), "undo.step", NULL, NULL, 0, PX_TAPE_ACTOR_HUMAN);

    /* M2: walk the band cursor back to this snapshot's anchor. */
    seek_band_to_anchor(snap->band_pos);

    return apply_snapshot(snap, &g_redo_stack, &g_redo_count);
}

int px_redo(void) {
    if (!g_redo_stack) return 0;

    px_undo_snapshot* snap = g_redo_stack;
    g_redo_stack = snap->next;
    g_redo_count--;

    /* THE BAND RECORD: the cursor walks forward — a move. */
    px_tape_append(px__band(), "redo.step", NULL, NULL, 0, PX_TAPE_ACTOR_HUMAN);

    /* M2: walk the band cursor forward to the restored anchor. */
    seek_band_to_anchor(snap->band_pos);

    return apply_snapshot(snap, &g_undo_stack, &g_undo_count);
}
