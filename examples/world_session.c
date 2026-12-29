/*
 * world_session.c — the world kernel's world tour (ADR-0114): the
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
 *   - the world presents itself: object nodes resolve against
 *     the presented world at frame_end — the rects render
 *     themselves, and a buffered move moves the frame before
 *     commit (K5, ADR-0117)
 */
#include "planex/world.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- the vocabulary: a rect that locks --------------------------- */
static bool afford_unlocked(void *ctx, world_obj_id id,
                            const char *fields)
{
    (void)ctx; (void)id;
    return strstr(fields, "\"locked\":true") == NULL;
}
static bool afford_locked(void *ctx, world_obj_id id,
                          const char *fields)
{
    (void)ctx; (void)id;
    return strstr(fields, "\"locked\":true") != NULL;
}
static const world_verb rect_verbs[] = {
    {"move",   afford_unlocked},
    {"lock",   afford_unlocked},
    {"unlock", afford_locked},
    {NULL, NULL},
};

/* ---- the derived value: the board's right edge -------------------- */
typedef struct { world_obj_id a; world_obj_id b; } edge_ctx;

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

/* K5 (ADR-0117): the type's form — the rect's own position and
 * label, straight from the fields at the revision */
static void present_rect(void *ctx, world_obj_id id, const char *type,
                         const char *fields_json, world_node *into)
{
    char text[32];
    double x = json_num(fields_json, "x");
    double y = json_num(fields_json, "y");
    (void)ctx; (void)id; (void)type;
    snprintf(text, sizeof(text), "x=%g", x);
    world_node_text(into, text);
    world_node_rect(into, x * 10.0, y * 10.0, 8, 8);
}
static const world_type_def rect_def = {"rect", rect_verbs, present_rect,
                                        NULL};

static double d_edge(void *ctx, world_read *r)
{
    edge_ctx *e = (edge_ctx *)ctx;
    double xa = -1.0, xb = -1.0;
    const char *fa = world_read_fields(r, e->a);
    if (fa) xa = json_num(fa, "x");   /* extract NOW: a read's borrow
                                       * ends at the reader's NEXT
                                       * call (the tracked-reader
                                       * discipline) */
    {
        const char *fb = world_read_fields(r, e->b);
        if (fb) xb = json_num(fb, "x");
    }
    return xa > xb ? xa : xb;
}

/* one frame: the derived edge settles FIRST (frame_end settles),
 * then the tree presents the settled value */
static void render_frame(world *a, edge_ctx *e)
{
    world_node *root, *label;
    char text[48];

    root = world_frame_begin(a);
    /* K5: the rects present THEMSELVES — the node binds the id,
     * the type's present fn fills it from the fields at the
     * revision (after settle, before any walk) */
    (void)world_node_object(root, e->a);
    (void)world_node_object(root, e->b);
    snprintf(text, sizeof(text), "edge = %.0f",
             world_derive_value(a, "edge"));
    label = world_node_child(root, "label", "edge");
    world_node_text(label, text);
    (void)world_frame_end(a);
}

int main(void)
{
    world *a = world_open("world");
    world_obj_id ra, rb;
    world_turn *t;
    edge_ctx e;
    const char *verbs[8];
    size_t n;
    char dump_before[2048];

    puts("== the world kernel: the world session, four mechanisms ==\n");

    world_vocab_define(a, &rect_def);
    ra = world_create(a, "rect", "{\"x\":1,\"y\":1}", WORLD_HUMAN);
    rb = world_create(a, "rect", "{\"x\":5,\"y\":1}", WORLD_HUMAN);
    printf("[K1] two rects minted: ids %lld, %lld (kernel-minted, "
           "never reused)\n",
           (long long)ra, (long long)rb);
    printf("[K1] the world is a fold:\n  %s\n", world_dump(a));

    e.a = ra;
    e.b = rb;
    (void)world_derive_new(a, "edge", d_edge, &e);
    (void)world_settle(a);
    printf("[K3] the edge derive settles: %.0f\n",
           world_derive_value(a, "edge"));
    render_frame(a, &e);
    printf("[K3] the frame carries the settled edge:\n  %s\n\n",
           world_serialize(a));

    /* --- the turn in flight: buffered acts, provisional world --- */
    t = world_turn_open(a, WORLD_HUMAN);
    (void)world_turn_read(t, ra);
    {
        int bok = world_turn_act(t, ra, "move", "{\"x\":8,\"y\":1}");
        printf("[K2] the turn buffers a move of rect %lld to x=8 "
               "(buffered=%d, provisional=%s)\n",
               (long long)ra, bok, world_turn_get(t, ra));
    }
    printf("[K2] the ledger does not move (dump unchanged)\n");
    (void)world_settle(a);
    {
        double mid = world_derive_value(a, "edge");
        printf("[K3] settlement sees the provisional world: edge = "
               "%.0f (the move, mid-flight)\n", mid);
    }
    render_frame(a, &e);
    printf("  %s\n", world_serialize(a));
    snprintf(dump_before, sizeof(dump_before), "%s", world_dump(a));

    /* --- abort: the turn never happened ------------------------- */
    world_turn_abort(t);
    (void)world_settle(a);
    printf("[K2] abort: the world is byte-identical (%s), the edge "
           "is back to %.0f\n\n",
           strcmp(world_dump(a), dump_before) == 0 ? "yes" : "NO",
           world_derive_value(a, "edge"));

    /* --- commit: the buffered acts land through the gate -------- */
    t = world_turn_open(a, WORLD_HUMAN);
    (void)world_turn_read(t, ra);
    (void)world_turn_act(t, ra, "move", "{\"x\":3,\"y\":1}");
    printf("[K2] a second turn moves rect %lld to x=3\n", (long long)ra);
    if (world_turn_commit(t) == 1) {
        printf("[K2] commit: the ledger gained the act\n  %s\n",
               world_dump(a));
        (void)world_settle(a);
        printf("[K3] the edge follows: %.0f\n\n",
               world_derive_value(a, "edge"));
    }

    /* --- the stale case: another actor crosses the base --------- */
    t = world_turn_open(a, WORLD_HUMAN);
    (void)world_turn_read(t, rb);
    (void)world_act(a, rb, "move", "{\"x\":9,\"y\":1}", WORLD_MACHINE);
    {
        /* the turn wants to move rb too — buffer its act BEFORE the
         * comparison (an empty turn is not an act) */
        world_obj_id conf[4];
        int bok = world_turn_act(t, rb, "move", "{\"x\":6,\"y\":1}");
        int ok = world_turn_commit(t);
        size_t nconf = world_turn_conflicts(t, conf, 4);
        printf("[K2] the machine moved rect %lld under the turn "
               "(buffered=%d): commit=%d conflicts=%zu",
               (long long)rb, bok, ok, nconf);
        if (nconf) printf(" [%lld]", (long long)conf[0]);
        puts("");
        printf("[K2] nothing was applied: rect %lld is at %s\n",
               (long long)rb, world_fields(a, rb));
        printf("[K2] the actor overrides visibly: force=%d\n",
               world_turn_force(t));
        (void)world_settle(a);
        printf("[K3] the edge is now %.0f\n\n",
               world_derive_value(a, "edge"));
    }

    /* --- the vocabulary: affordances follow the state ----------- */
    n = world_affordances(a, ra, verbs, 8);
    printf("[K4] rect %lld affords %zu:", (long long)ra, n);
    {
        size_t i;
        for (i = 0; i < n; i++) printf(" %s", verbs[i]);
        puts("");
    }
    (void)world_act(a, ra, "lock",
                         "{\"x\":3,\"y\":1,\"locked\":true}", WORLD_HUMAN);
    n = world_affordances(a, ra, verbs, 8);
    printf("[K4] locked, it affords %zu:", n);
    {
        size_t i;
        for (i = 0; i < n; i++) printf(" %s", verbs[i]);
        puts("");
    }
    t = world_turn_open(a, WORLD_HUMAN);
    printf("[K4] the turn refuses to move a locked rect: %d\n",
           world_turn_act(t, ra, "move", "{\"x\":4}") == 0);
    world_turn_abort(t);

    /* --- undo rolls the whole world ------------------------------ */
    world_undo(a);                    /* undo the lock */
    (void)world_settle(a);
    n = world_affordances(a, ra, verbs, 8);
    printf("[K1] undo: affordances roll back with the world (%zu: "
           "%s ...)\n\n", n, n ? verbs[0] : "-");

    /* --- the consistency audit (ADR-0118): the book's
     * verification clause, demonstrated live --------------------- */
    printf("[K5] the audit is quiet on a fresh picture: %zu\n",
           world_frame_audit(a));
    (void)world_erase(a, rb, WORLD_HUMAN);   /* the world moved; the
                                              * picture still shows
                                              * the erased rect */
    printf("[K5] the audit flags the ghost (an erased rect still "
           "on the picture): %zu\n", world_frame_audit(a));
    render_frame(a, &e);                     /* the picture catches
                                              * up: the audit clears */
    printf("[K5] re-framed, the audit clears: %zu\n",
           world_frame_audit(a));
    world_undo(a);                           /* undo the erase */
    (void)world_settle(a);
    render_frame(a, &e);
    printf("[K5] undo restored the rect, the audit stays quiet: "
           "%zu\n", world_frame_audit(a));
    world_undo(a); world_undo(a);            /* roll past the frame's
                                              * own entry: the ledger
                                              * withdrew the picture's
                                              * provenance */
    printf("[K5] the audit flags withdrawn provenance (undo past "
           "the picture's own entry): %zu\n", world_frame_audit(a));
    world_redo(a); world_redo(a);            /* the entry returns */
    printf("[K5] redo restores the provenance: %zu\n\n",
           world_frame_audit(a));

    printf("[K1] the whole ledger, one history:\n%s\n", world_dump(a));
    world_close(a);
    return 0;
}
