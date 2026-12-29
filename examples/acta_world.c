/*
 * acta_world.c — the Acta kernel's world tour (ADR-0114): the
 * third-edition face, one board, every mechanism exercised once.
 * stdout only.
 *
 * The tour demonstrates the world session's thesis end to end:
 *   - the world is a FOLD of world.* entries — objects with
 *     kernel-minted identity, undo rolls them (K1)
 *   - an act is a TURN: buffered moves are invisible to the ledger
 *     until commit; abort leaves nothing behind; a stale read
 *     refuses loudly (K2)
 *   - derived values settle by tracked dependency before the
 *     frame presents them — the turn in flight moves what the
 *     frame shows (K3)
 *   - affordances are a function of the world's state: lock the
 *     rect and "move" disappears from the list (K4)
 */
#include "planex/acta.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the vocabulary: a rect that locks --------------------------- */
static bool afford_unlocked(void *ctx, acta_obj_id id,
                            const char *fields)
{
    (void)ctx; (void)id;
    return strstr(fields, "\"locked\":true") == NULL;
}
static bool afford_locked(void *ctx, acta_obj_id id,
                          const char *fields)
{
    (void)ctx; (void)id;
    return strstr(fields, "\"locked\":true") != NULL;
}
static const acta_verb rect_verbs[] = {
    {"move",   afford_unlocked},
    {"lock",   afford_unlocked},
    {"unlock", afford_locked},
    {NULL, NULL},
};
static const acta_type_def rect_def = {"rect", rect_verbs, NULL};

/* ---- the derived value: the board's right edge -------------------- */
typedef struct { acta_obj_id a; acta_obj_id b; } edge_ctx;

static double json_num(const char *json, const char *key)
{
    char pat[24];
    char *hit;
    int sn = snprintf(pat, sizeof(pat), "\"%s\":", key);
    if (sn <= 0 || (size_t)sn >= sizeof(pat)) return -1.0;
    hit = strstr((char *)json, pat);
    if (!hit) return -1.0;
    return strtod(hit + sn, NULL);
}

static double d_edge(void *ctx, acta_read *r)
{
    edge_ctx *e = (edge_ctx *)ctx;
    double xa = -1.0, xb = -1.0;
    const char *fa = acta_read_fields(r, e->a);
    if (fa) xa = json_num(fa, "x");   /* extract NOW: a read's borrow
                                       * ends at the reader's NEXT
                                       * call (the tracked-reader
                                       * discipline) */
    {
        const char *fb = acta_read_fields(r, e->b);
        if (fb) xb = json_num(fb, "x");
    }
    return xa > xb ? xa : xb;
}

/* one frame: the derived edge settles FIRST (frame_end settles),
 * then the tree presents the settled value */
static void render_frame(acta *a, edge_ctx *e)
{
    acta_node *root, *label;
    char text[48];

    root = acta_frame_begin(a);
    snprintf(text, sizeof(text), "edge = %.0f",
             acta_derive_value(a, "edge"));
    label = acta_node_child(root, "label", "edge");
    acta_node_text(label, text);
    (void)acta_frame_end(a);
    (void)e;
}

int main(void)
{
    acta *a = acta_open("world");
    acta_obj_id ra, rb;
    acta_turn *t;
    edge_ctx e;
    const char *verbs[8];
    size_t n;
    char dump_before[2048];

    puts("== the Acta kernel: the world session, four mechanisms ==\n");

    acta_vocab_define(a, &rect_def);
    ra = acta_world_create(a, "rect", "{\"x\":1,\"y\":1}", ACTA_HUMAN);
    rb = acta_world_create(a, "rect", "{\"x\":5,\"y\":1}", ACTA_HUMAN);
    printf("[K1] two rects minted: ids %lld, %lld (kernel-minted, "
           "never reused)\n",
           (long long)ra, (long long)rb);
    printf("[K1] the world is a fold:\n  %s\n", acta_dump(a));

    e.a = ra;
    e.b = rb;
    (void)acta_derive_new(a, "edge", d_edge, &e);
    (void)acta_settle(a);
    printf("[K3] the edge derive settles: %.0f\n",
           acta_derive_value(a, "edge"));
    render_frame(a, &e);
    printf("[K3] the frame carries the settled edge:\n  %s\n\n",
           acta_serialize(a));

    /* --- the turn in flight: buffered acts, provisional world --- */
    t = acta_turn_open(a, ACTA_HUMAN);
    (void)acta_turn_read(t, ra);
    {
        int bok = acta_turn_act(t, ra, "move", "{\"x\":8,\"y\":1}");
        printf("[K2] the turn buffers a move of rect %lld to x=8 "
               "(buffered=%d, provisional=%s)\n",
               (long long)ra, bok, acta_turn_get(t, ra));
    }
    printf("[K2] the ledger does not move (dump unchanged)\n");
    (void)acta_settle(a);
    {
        double mid = acta_derive_value(a, "edge");
        printf("[K3] settlement sees the provisional world: edge = "
               "%.0f (the move, mid-flight)\n", mid);
    }
    render_frame(a, &e);
    printf("  %s\n", acta_serialize(a));
    snprintf(dump_before, sizeof(dump_before), "%s", acta_dump(a));

    /* --- abort: the turn never happened ------------------------- */
    acta_turn_abort(t);
    (void)acta_settle(a);
    printf("[K2] abort: the world is byte-identical (%s), the edge "
           "is back to %.0f\n\n",
           strcmp(acta_dump(a), dump_before) == 0 ? "yes" : "NO",
           acta_derive_value(a, "edge"));

    /* --- commit: the buffered acts land through the gate -------- */
    t = acta_turn_open(a, ACTA_HUMAN);
    (void)acta_turn_read(t, ra);
    (void)acta_turn_act(t, ra, "move", "{\"x\":3,\"y\":1}");
    printf("[K2] a second turn moves rect %lld to x=3\n", (long long)ra);
    if (acta_turn_commit(t) == 1) {
        printf("[K2] commit: the ledger gained the act\n  %s\n",
               acta_dump(a));
        (void)acta_settle(a);
        printf("[K3] the edge follows: %.0f\n\n",
               acta_derive_value(a, "edge"));
    }

    /* --- the stale case: another actor crosses the base --------- */
    t = acta_turn_open(a, ACTA_HUMAN);
    (void)acta_turn_read(t, rb);
    (void)acta_world_act(a, rb, "move", "{\"x\":9,\"y\":1}", ACTA_MACHINE);
    {
        /* the turn wants to move rb too — buffer its act BEFORE the
         * comparison (an empty turn is not an act) */
        acta_obj_id conf[4];
        int bok = acta_turn_act(t, rb, "move", "{\"x\":6,\"y\":1}");
        int ok = acta_turn_commit(t);
        size_t nconf = acta_turn_conflicts(t, conf, 4);
        printf("[K2] the machine moved rect %lld under the turn "
               "(buffered=%d): commit=%d conflicts=%zu",
               (long long)rb, bok, ok, nconf);
        if (nconf) printf(" [%lld]", (long long)conf[0]);
        puts("");
        printf("[K2] nothing was applied: rect %lld is at %s\n",
               (long long)rb, acta_world_fields(a, rb));
        printf("[K2] the actor overrides visibly: force=%d\n",
               acta_turn_force(t));
        (void)acta_settle(a);
        printf("[K3] the edge is now %.0f\n\n",
               acta_derive_value(a, "edge"));
    }

    /* --- the vocabulary: affordances follow the state ----------- */
    n = acta_affordances(a, ra, verbs, 8);
    printf("[K4] rect %lld affords %zu:", (long long)ra, n);
    {
        size_t i;
        for (i = 0; i < n; i++) printf(" %s", verbs[i]);
        puts("");
    }
    (void)acta_world_act(a, ra, "lock",
                         "{\"x\":3,\"y\":1,\"locked\":true}", ACTA_HUMAN);
    n = acta_affordances(a, ra, verbs, 8);
    printf("[K4] locked, it affords %zu:", n);
    {
        size_t i;
        for (i = 0; i < n; i++) printf(" %s", verbs[i]);
        puts("");
    }
    t = acta_turn_open(a, ACTA_HUMAN);
    printf("[K4] the turn refuses to move a locked rect: %d\n",
           acta_turn_act(t, ra, "move", "{\"x\":4}") == 0);
    acta_turn_abort(t);

    /* --- undo rolls the whole world ------------------------------ */
    acta_undo(a);                    /* undo the lock */
    (void)acta_settle(a);
    n = acta_affordances(a, ra, verbs, 8);
    printf("[K1] undo: affordances roll back with the world (%zu: "
           "%s ...)\n\n", n, n ? verbs[0] : "-");

    printf("[K1] the whole ledger, one history:\n%s\n", acta_dump(a));
    acta_close(a);
    return 0;
}
