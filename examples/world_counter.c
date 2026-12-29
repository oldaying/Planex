/*
 * world_counter.c — the world kernel's canonical tour (ADR-0097): one
 * counter, one button, every law exercised once. stdout only.
 *
 * The tour demonstrates the kernel's thesis end to end:
 *   - the app's state is a FOLD of the ledger (L2) — nothing else
 *   - the view is rebuilt per frame as a typed tree (L5) whose
 *     repair readout lands in the ledger (L4)
 *   - a click is a typed command on a named object (L6), the
 *     increment justifies itself by that command
 *   - animation is a behavior: sampled, never an entry (L3)
 *   - the machine's save runs the commitment protocol (L7)
 *   - undo/redo are cursor motions (L2); the machine's phases and
 *     promises fold back with them (L6/L7)
 *   - budgets derive from the cited constants (L8)
 */
#include "planex/world.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    int       count;
    world_seq  last_cmd;
} app_state;

static void fold_state(void *acc, const world_entry *e)
{
    app_state *s = (app_state *)acc;
    if (strcmp(e->kind, "count.inc") == 0) s->count++;
    if (strcmp(e->kind, "act.command") == 0) s->last_cmd = e->seq;
}

/* a pure function of the tick: same tick, same value (law L3) */
static double wave(void *ctx, world_tick t)
{
    (void)ctx;
    return (double)(t % 7) / 7.0;
}

static const world_transition press_table[] = {
    { "press",   "idle",    "press.begin",  "pressed" },
    { "release", "pressed", "press.commit", "idle"    },
};

/* one frame: fold the state, sample the behavior DURING the build
 * (the presenter's actual position), project the typed tree */
static void render_frame(world *a, world_behavior *b)
{
    app_state s = { 0, 0 };
    world_node *root, *label, *meter, *btn;
    char text[32];
    double w;

    world_fold(a, fold_state, &s);

    root = world_frame_begin(a);
    w = world_behavior_sample(b);          /* inside the frame: the
                                          * sample feeds this frame */
    label = world_node_child(root, "label", "count");
    snprintf(text, sizeof(text), "count = %d", s.count);
    world_node_text(label, text);
    world_node_value(label, (double)s.count);
    meter = world_node_child(root, "meter", "wave");
    world_node_value(meter, w);            /* time-varying, entry-free */
    btn = world_node_child(root, "button", "inc");
    world_node_text(btn, "+1");
    world_node_rect(btn, 0, 0, 20, 10);
    (void)world_frame_end(a);
}

int main(void)
{
    world *a = world_open("counter");
    world_behavior *b = world_behavior_new(a, "wave", wave, NULL);
    world_interactor *press =
        world_interactor_new(a, "press", "idle", press_table, 2);
    world_protocol *save;
    app_state s = { 0, 0 };
    const world_node *hit;
    const world_trace *t;
    world_seq cmd, inc, pr1, pr2, chain[4];
    char text[32];

    puts("== the world kernel: one counter, eight laws ==\n");

    /* --- frame 1: the projection (L5) and its readout (L4) --- */
    render_frame(a, b);
    printf("[L5] frame 1 serialized (canonical bytes):\n  %s\n",
           world_serialize(a));
    t = world_trace_last(a);
    printf("[L4] frame 1 readout: nodes=%d added=%d removed=%d "
           "changed=%d depth=%d sampled=%d\n\n",
           t->nodes, t->added, t->removed, t->changed, t->depth,
           t->sampled);

    /* --- the click: typed hit → typed command (L6) --- */
    hit = world_hit(a, 10, 5);
    printf("[L5] hit(10,5) -> %s (identity is the path)\n",
           world_node_path(hit));
    cmd = world_command(a, world_node_path(hit), "activate", 10, 5);
    inc = world_commit(a, "count.inc", "{\"n\":1}", &cmd, 1,
                      WORLD_HUMAN, NULL);
    memset(&s, 0, sizeof(s));
    world_fold(a, fold_state, &s);
    snprintf(text, sizeof(text), "count = %d", s.count);
    printf("[L6] command seq=%lld -> increment seq=%lld; "
           "state after fold: \"%s\"\n",
           (long long)cmd, (long long)inc, text);
    {
        size_t depth = world_why(a, inc, chain, 4);
        printf("[L2] the increment justifies itself by its command: "
               "why(%lld) -> depth=%zu chain=[%lld, %lld]\n\n",
               (long long)inc, depth,
               (long long)chain[0], (long long)chain[1]);
    }

    /* --- the press machine: transitions are entries (L6) --- */
    world_mount(a, press, "/counter/inc");
    pr1 = world_dispatch(a, press, "press", "/counter/inc");
    pr2 = world_dispatch(a, press, "release", "/counter/inc");
    printf("[L6] press machine: begin seq=%lld, commit seq=%lld "
           "(transitions are entries; unmounted dispatch does "
           "nothing)\n\n", (long long)pr1, (long long)pr2);

    /* --- frame 2: the repair touches exactly what changed (L4) --- */
    render_frame(a, b);
    t = world_trace_last(a);
    printf("[L4] frame 2 readout: nodes=%d added=%d removed=%d "
           "changed=%d (the count label AND the wave meter — the "
           "projection tracks state and sampled time)\n\n",
           t->nodes, t->added, t->removed, t->changed);

    /* --- behaviors: sampled, not history (L3) --- */
    {
        size_t before = world_len(a);
        double v1 = world_behavior_sample(b);
        (void)world_behavior_sample(b);
        world_seq c = world_behavior_commit(b, v1);
        printf("[L3] wave(%.17g): two samples wrote %zu entries; "
               "the commit is seq=%lld\n\n",
               v1, world_len(a) - before - 1, (long long)c);
    }

    /* --- the machine's promise: the protocol (L7) --- */
    save = world_protocol_open(a, "save", "persist");
    printf("[L7] promise \"save\" open: %s\n",
           world_protocol_is_open(save) ? "yes" : "no");
    {
        world_seq done = world_protocol_complete(save, "{\"ok\":true}");
        size_t depth = world_why(a, done, chain, 4);
        printf("[L7] complete seq=%lld, why -> [%lld, %lld] "
               "(the closure names its promise)\n",
               (long long)done, (long long)chain[0],
               (long long)chain[1]);
        (void)depth;
    }
    world_undo(a);
    printf("[L7] one undo: the promise is open again: %s "
           "(protocol state is a fold, not a flag)\n",
           world_protocol_is_open(save) ? "yes" : "no");
    world_redo(a);
    printf("[L7] one redo: the promise is closed again: %s\n\n",
           world_protocol_is_open(save) ? "yes" : "no");

    /* --- undo / redo: cursor motions the whole system obeys (L2) --- */
    while (world_can_undo(a)) world_undo(a);
    memset(&s, 0, sizeof(s));
    world_fold(a, fold_state, &s);
    printf("[L2] undo to the beginning: len=%zu, count=%d "
           "(the increment itself is gone)\n",
           world_len(a), s.count);
    while (world_can_redo(a)) world_redo(a);
    memset(&s, 0, sizeof(s));
    world_fold(a, fold_state, &s);
    printf("[L2] redo to the end: len=%zu, count=%d "
           "(every act returns, in order)\n\n",
           world_len(a), s.count);

    /* --- constants: the coupling's physics, cited (L8) --- */
    printf("[L8] constants: cycle=%dms perceptual=%dms motor=%dms "
           "attention=%dms wm=%d chunks bandwidth=%d bits/s\n",
           WORLD_CONSTANTS.cycle_ms, WORLD_CONSTANTS.perceptual_ms,
           WORLD_CONSTANTS.motor_ms, WORLD_CONSTANTS.attention_ms,
           WORLD_CONSTANTS.wm_chunks,
           WORLD_CONSTANTS.human_bits_per_sec);
    printf("[L8] a 16.6ms frame at 12ms cost earns LOD %d "
           "(FULL=3)\n\n", (int)world_budget_decide(16.6, 12.0));

    /* --- the whole session, canonically (L2: the shared record) --- */
    printf("== the visible ledger (wall time excluded) ==\n%s",
           world_dump(a));

    world_close(a);
    return 0;
}
