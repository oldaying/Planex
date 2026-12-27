/*
 * acta_counter.c — the Acta kernel's canonical tour (ADR-0097): one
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
#include "planex/acta.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    int       count;
    acta_seq  last_cmd;
} app_state;

static void fold_state(void *acc, const acta_entry *e)
{
    app_state *s = (app_state *)acc;
    if (strcmp(e->kind, "count.inc") == 0) s->count++;
    if (strcmp(e->kind, "act.command") == 0) s->last_cmd = e->seq;
}

/* a pure function of the tick: same tick, same value (law L3) */
static double wave(void *ctx, acta_tick t)
{
    (void)ctx;
    return (double)(t % 7) / 7.0;
}

static const acta_transition press_table[] = {
    { "press",   "idle",    "press.begin",  "pressed" },
    { "release", "pressed", "press.commit", "idle"    },
};

/* one frame: fold the state, sample the behavior DURING the build
 * (the presenter's actual position), project the typed tree */
static void render_frame(acta *a, acta_behavior *b)
{
    app_state s = { 0, 0 };
    acta_node *root, *label, *meter, *btn;
    char text[32];
    double w;

    acta_fold(a, fold_state, &s);

    root = acta_frame_begin(a);
    w = acta_behavior_sample(b);          /* inside the frame: the
                                          * sample feeds this frame */
    label = acta_node_child(root, "label", "count");
    snprintf(text, sizeof(text), "count = %d", s.count);
    acta_node_text(label, text);
    acta_node_value(label, (double)s.count);
    meter = acta_node_child(root, "meter", "wave");
    acta_node_value(meter, w);            /* time-varying, entry-free */
    btn = acta_node_child(root, "button", "inc");
    acta_node_text(btn, "+1");
    acta_node_rect(btn, 0, 0, 20, 10);
    (void)acta_frame_end(a);
}

int main(void)
{
    acta *a = acta_open("counter");
    acta_behavior *b = acta_behavior_new(a, "wave", wave, NULL);
    acta_interactor *press =
        acta_interactor_new(a, "press", "idle", press_table, 2);
    acta_protocol *save;
    app_state s = { 0, 0 };
    const acta_node *hit;
    const acta_trace *t;
    acta_seq cmd, inc, pr1, pr2, chain[4];
    char text[32];

    puts("== the Acta kernel: one counter, eight laws ==\n");

    /* --- frame 1: the projection (L5) and its readout (L4) --- */
    render_frame(a, b);
    printf("[L5] frame 1 serialized (canonical bytes):\n  %s\n",
           acta_serialize(a));
    t = acta_trace_last(a);
    printf("[L4] frame 1 readout: nodes=%d added=%d removed=%d "
           "changed=%d depth=%d sampled=%d\n\n",
           t->nodes, t->added, t->removed, t->changed, t->depth,
           t->sampled);

    /* --- the click: typed hit → typed command (L6) --- */
    hit = acta_hit(a, 10, 5);
    printf("[L5] hit(10,5) -> %s (identity is the path)\n",
           acta_node_path(hit));
    cmd = acta_command(a, acta_node_path(hit), "activate", 10, 5);
    inc = acta_commit(a, "count.inc", "{\"n\":1}", &cmd, 1,
                      ACTA_HUMAN, NULL);
    memset(&s, 0, sizeof(s));
    acta_fold(a, fold_state, &s);
    snprintf(text, sizeof(text), "count = %d", s.count);
    printf("[L6] command seq=%lld -> increment seq=%lld; "
           "state after fold: \"%s\"\n",
           (long long)cmd, (long long)inc, text);
    {
        size_t depth = acta_why(a, inc, chain, 4);
        printf("[L2] the increment justifies itself by its command: "
               "why(%lld) -> depth=%zu chain=[%lld, %lld]\n\n",
               (long long)inc, depth,
               (long long)chain[0], (long long)chain[1]);
    }

    /* --- the press machine: transitions are entries (L6) --- */
    acta_mount(a, press, "/counter/inc");
    pr1 = acta_dispatch(a, press, "press", "/counter/inc");
    pr2 = acta_dispatch(a, press, "release", "/counter/inc");
    printf("[L6] press machine: begin seq=%lld, commit seq=%lld "
           "(transitions are entries; unmounted dispatch does "
           "nothing)\n\n", (long long)pr1, (long long)pr2);

    /* --- frame 2: the repair touches exactly what changed (L4) --- */
    render_frame(a, b);
    t = acta_trace_last(a);
    printf("[L4] frame 2 readout: nodes=%d added=%d removed=%d "
           "changed=%d (the count label AND the wave meter — the "
           "projection tracks state and sampled time)\n\n",
           t->nodes, t->added, t->removed, t->changed);

    /* --- behaviors: sampled, not history (L3) --- */
    {
        size_t before = acta_len(a);
        double v1 = acta_behavior_sample(b);
        (void)acta_behavior_sample(b);
        acta_seq c = acta_behavior_commit(b, v1);
        printf("[L3] wave(%.17g): two samples wrote %zu entries; "
               "the commit is seq=%lld\n\n",
               v1, acta_len(a) - before - 1, (long long)c);
    }

    /* --- the machine's promise: the protocol (L7) --- */
    save = acta_protocol_open(a, "save", "persist");
    printf("[L7] promise \"save\" open: %s\n",
           acta_protocol_is_open(save) ? "yes" : "no");
    {
        acta_seq done = acta_protocol_complete(save, "{\"ok\":true}");
        size_t depth = acta_why(a, done, chain, 4);
        printf("[L7] complete seq=%lld, why -> [%lld, %lld] "
               "(the closure names its promise)\n",
               (long long)done, (long long)chain[0],
               (long long)chain[1]);
        (void)depth;
    }
    acta_undo(a);
    printf("[L7] one undo: the promise is open again: %s "
           "(protocol state is a fold, not a flag)\n",
           acta_protocol_is_open(save) ? "yes" : "no");
    acta_redo(a);
    printf("[L7] one redo: the promise is closed again: %s\n\n",
           acta_protocol_is_open(save) ? "yes" : "no");

    /* --- undo / redo: cursor motions the whole system obeys (L2) --- */
    while (acta_can_undo(a)) acta_undo(a);
    memset(&s, 0, sizeof(s));
    acta_fold(a, fold_state, &s);
    printf("[L2] undo to the beginning: len=%zu, count=%d "
           "(the increment itself is gone)\n",
           acta_len(a), s.count);
    while (acta_can_redo(a)) acta_redo(a);
    memset(&s, 0, sizeof(s));
    acta_fold(a, fold_state, &s);
    printf("[L2] redo to the end: len=%zu, count=%d "
           "(every act returns, in order)\n\n",
           acta_len(a), s.count);

    /* --- constants: the coupling's physics, cited (L8) --- */
    printf("[L8] constants: cycle=%dms perceptual=%dms motor=%dms "
           "attention=%dms wm=%d chunks bandwidth=%d bits/s\n",
           ACTA_CONSTANTS.cycle_ms, ACTA_CONSTANTS.perceptual_ms,
           ACTA_CONSTANTS.motor_ms, ACTA_CONSTANTS.attention_ms,
           ACTA_CONSTANTS.wm_chunks,
           ACTA_CONSTANTS.human_bits_per_sec);
    printf("[L8] a 16.6ms frame at 12ms cost earns LOD %d "
           "(FULL=3)\n\n", (int)acta_budget_decide(16.6, 12.0));

    /* --- the whole session, canonically (L2: the shared record) --- */
    printf("== the visible ledger (wall time excluded) ==\n%s",
           acta_dump(a));

    acta_close(a);
    return 0;
}
