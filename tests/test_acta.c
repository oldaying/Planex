/*
 * test_acta.c — the Acta law battery (ADR-0097): one test per law
 * claim, each named after the law it pins. The battery is the
 * kernel's identity proof (the 108-law battery's successor shape):
 * every law of the route doc has at least one test here, and the
 * run prints "ALL LAWS VERIFIED" only when all pass.
 *
 * Build: make BACKEND=headless test_acta   (or the cmake target)
 */
#include "planex/acta.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0, g_fail = 0;

#define LAW(name, cond) do {                                      \
    if (cond) { g_pass++; printf("ok  - %s\n", name); }           \
    else      { g_fail++; printf("FAIL %s\n", name); }            \
} while (0)

/* ---- a deterministic behavior fn: pure in the tick ---------------- */
static double saw(void *ctx, acta_tick t)
{
    (void)ctx;
    return (double)(t % 7);
}

/* ---- fold helpers ------------------------------------------------- */
typedef struct { const char *kind; int n; } count_ctx;

static void count_kind(void *acc, const acta_entry *e)
{
    count_ctx *c = (count_ctx *)acc;
    if (c->kind && strcmp(e->kind, c->kind) == 0) c->n++;
}

/* counts every record the fold visits (the compaction law's
 * total: the epoch participates as ONE record) */
static void count_all(void *acc, const acta_entry *e)
{
    (void)e;
    (*(int *)acc)++;
}

typedef struct { int count; acta_seq last_cmd; } counter_state;

static void counter_fold(void *acc, const acta_entry *e)
{
    counter_state *s = (counter_state *)acc;
    if (strcmp(e->kind, "count.inc") == 0) s->count++;
    if (strcmp(e->kind, "act.command") == 0) s->last_cmd = e->seq;
}

/* extract the tree section of a frame payload (after the trace) */
static const char *tree_section(const char *payload)
{
    return strstr(payload, "\"tree\":");
}

int main(void)
{
    /* ============ L2: the ledger and the cursor ============ */
    {
        acta *a = acta_open("t");
        acta_seq s1, s2, s3;
        count_ctx cc = { "count.inc", 0 };
        counter_state st = { 0, 0 };

        s1 = acta_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                         ACTA_HUMAN, NULL);
        s2 = acta_commit(a, "count.inc", "{\"n\":2}", NULL, 0,
                         ACTA_HUMAN, NULL);
        s3 = acta_commit(a, "note", "x", &s1, 1, ACTA_MACHINE, NULL);
        LAW("L2.1 commit returns dense seqs 1,2,3",
            s1 == 1 && s2 == 2 && s3 == 3);
        LAW("L2.2 len == visible count", acta_len(a) == 3);

        acta_fold(a, count_kind, &cc);
        LAW("L2.3 fold sees exactly the visible prefix", cc.n == 2);

        /* backward-only justification */
        LAW("L2.4 just may not cite the future: seq 99 rejected",
            acta_commit(a, "bad", "{}", (acta_seq[]){99}, 1,
                        ACTA_HUMAN, NULL) == 0);
        LAW("L2.5 rejected commit writes nothing", acta_len(a) == 3);

        /* why chain (before any truncation) */
        {
            acta_seq chain[4];
            size_t n = acta_why(a, s3, chain, 4);
            LAW("L2.6 why() walks the justification chain",
                n == 2 && chain[0] == 3 && chain[1] == 1);
        }

        /* undo / redo */
        acta_undo(a);
        LAW("L2.7 undo shrinks the visible present", acta_len(a) == 2);
        LAW("L2.8 at() beyond cursor is NULL (invisible tail)",
            acta_at(a, 3) == NULL);
        acta_redo(a);
        LAW("L2.9 redo restores", acta_len(a) == 3);

        /* truncation: a new act after undo forks no history */
        acta_undo(a);
        acta_undo(a);
        acta_commit(a, "count.inc", "{\"n\":3}", NULL, 0,
                    ACTA_HUMAN, NULL);
        LAW("L2.10 new act after undo truncates the tail (no redo)",
            !acta_can_redo(a) && acta_len(a) == 2);

        /* the app-state fold */
        memset(&st, 0, sizeof(st));
        acta_fold(a, counter_fold, &st);
        LAW("L2.11 state ≡ fold: counter sees 2 increments",
            st.count == 2);

        /* redo at the head is a no-op — the boundary the M2 mutant
         * (guard >= -> >) breaks; this law is its killer (the gap
         * ADR-0098's 5/5 claim missed, found by the baseline rerun) */
        LAW("L2.12 redo at the head returns 0 and moves nothing",
            acta_redo(a) == 0 && acta_len(a) == 2 &&
            acta_now(a) == 2);
        acta_close(a);
    }

    /* ============ L2 (cont.): compaction (ADR-0100) ============ */
    {
        acta *a = acta_open("fold");
        char *archive = NULL;
        acta_seq s[8], floor;
        char *dump_before;
        const char *dp;
        size_t n, k;
        acta_seq chain[4];
        count_ctx cc = { "acta.compact", 0 };
        acta_interactor *m;
        static const acta_transition press_table[] = {
            { "press", "idle", "press.begin", "pressed" },
        };

        for (k = 0; k < 6; k++)
            s[k] = acta_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                               ACTA_HUMAN, NULL);
        /* act 7 cites act 2: a justification that will cross the
         * fold boundary */
        s[6] = acta_commit(a, "note", "x", &s[1], 1, ACTA_MACHINE,
                           NULL);

        dp = acta_dump(a);
        dump_before = (char *)malloc(strlen(dp) + 1);
        strcpy(dump_before, dp);

        /* compact(keep=3): floor 4, live 5..7, checkpoint embedded */
        floor = acta_compact(a, 3, "{\"count\":4}", &archive);
        LAW("L2.13 compact folds the prefix and returns the floor",
            floor == 4 && acta_floor(a) == 4);
        LAW("L2.14 seqs are never renumbered: the kept window and "
            "the checkpoint ride intact",
            acta_len(a) == 7 && acta_head(a) == 7 &&
            acta_at(a, 7) && strcmp(acta_at(a, 7)->kind, "note") == 0 &&
            acta_at(a, 5) &&
            strcmp(acta_at(a, 5)->kind, "count.inc") == 0 &&
            acta_at(a, 4) &&
            strcmp(acta_at(a, 4)->kind, "acta.compact") == 0 &&
            strstr(acta_at(a, 4)->payload, "\"checkpoint\":{\"count\":4}"));
        LAW("L2.15 the folded prefix answers as the epoch (one record)",
            acta_at(a, 1) == acta_at(a, 2) &&
            strcmp(acta_at(a, 2)->kind, "acta.compact") == 0 &&
            acta_at(a, 0) == NULL);

        /* the archive is the folded segment's canonical dump:
         * byte-identical to the pre-compaction dump's first 4 lines */
        {
            size_t want = 0, got_len;
            int ok = archive != NULL;
            /* find the byte offset after line 4 of dump_before */
            int lines = 0;
            for (n = 0; dump_before[n]; n++) {
                if (dump_before[n] == '\n') {
                    lines++;
                    if (lines == 4) { want = n + 1; break; }
                }
            }
            got_len = archive ? strlen(archive) : 0;
            if (ok && (got_len != want ||
                       strncmp(archive, dump_before, want) != 0))
                ok = 0;
            LAW("L2.16 the archive is the folded segment's canonical "
                "dump (byte-identical handoff)", ok);
        }

        /* why across the boundary: the chain ends at the epoch */
        {
            size_t d = acta_why(a, s[6], chain, 4);
            LAW("L2.17 cross-boundary justifications land on the epoch",
                d == 2 && chain[0] == s[6] && chain[1] == 2 &&
                acta_at(a, chain[1]) != NULL &&
                strcmp(acta_at(a, chain[1])->kind,
                       "acta.compact") == 0);
        }

        /* the fold is the undo floor */
        {
            int ok = 1;
            while (acta_can_undo(a)) if (!acta_undo(a)) ok = 0;
            if (acta_now(a) != 4) ok = 0;         /* the floor, not 0 */
            if (acta_undo(a) != 0) ok = 0;        /* no deeper */
            if (acta_can_undo(a)) ok = 0;
            LAW("L2.18 the fold is the undo floor (the registered "
                "cost: depth traded for memory)", ok);
        }

        /* the fold visits the epoch exactly once (redo back to the
         * confirmed head first: the fold follows the cursor) */
        while (acta_can_redo(a)) acta_redo(a);
        {
            int total = 0;
            acta_fold(a, count_all, &total);
            n = (size_t)total;
        }
        acta_fold(a, count_kind, &cc);
        LAW("L2.19 state ≡ fold still holds: the epoch participates "
            "as ONE record (1 marker + 3 live)",
            n == 4 && cc.n == 1);

        /* compaction requires the confirmed present */
        acta_undo(a);                     /* cursor 6 < head 7 */
        LAW("L2.20 compaction requires the confirmed present "
            "(an undone tail is the caller's, not the kernel's)",
            acta_compact(a, 1, NULL, NULL) == -1 &&
            acta_floor(a) == 4 && acta_len(a) == 6);
        acta_redo(a);

        /* live machinery is never orphaned: the machine's last
         * transition (seq 8, the head) is inside ANY fold window
         * that reaches it — keep=0 folds everything, guard fires */
        m = acta_interactor_new(a, "press", "idle", press_table, 1);
        acta_mount(a, m, "/fold/x");
        (void)acta_dispatch(a, m, "press", "/fold/x");   /* seq 8 */
        LAW("L2.21 a machine's last transition inside the fold "
            "window is refused (nothing folded, floor unmoved)",
            acta_compact(a, 0, NULL, NULL) == -1 &&
            acta_floor(a) == 4);
        /* folding BELOW the live transition is fine: floor 5, the
         * epoch now merges two segments (seq 5 joins the fold) */
        {
            acta_seq f2 = acta_compact(a, 3, NULL, NULL);
            LAW("L2.21b folding below a live machine's last "
                "transition is allowed (segments merge into one epoch)",
                f2 == 5 && acta_floor(a) == 5 &&
                acta_at(a, 5) != NULL &&
                strcmp(acta_at(a, 5)->kind, "acta.compact") == 0 &&
                strstr(acta_at(a, 5)->payload, "\"segments\":2"));
            (void)f2;
        }

        free(archive);
        free(dump_before);
        acta_close(a);
    }

    /* L2.22 in isolation: a fresh session with no machines, so the
     * refusal can only come from the protocol guard */
    {
        acta *b = acta_open("fold2");
        acta_protocol *p;
        (void)acta_commit(b, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);
        (void)acta_commit(b, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);
        p = acta_protocol_open(b, "save", "persist");   /* seq 3 */
        LAW("L2.22 an open protocol's entry inside the fold window "
            "is refused (no machines to blame: the protocol guard)",
            p != NULL &&
            acta_compact(b, 0, NULL, NULL) == -1 &&
            acta_floor(b) == 0);
        acta_close(b);
    }

    /* ============ L1: one time source ============ */
    {
        acta *a = acta_open("t");
        acta_seq s;
        LAW("L1.1 empty session: now == 0", acta_now(a) == 0);
        s = acta_commit(a, "a", "{}", NULL, 0, ACTA_HUMAN, NULL);
        LAW("L1.2 the entry's identity IS its tick (now == seq)",
            acta_now(a) == s && s == 1);
        acta_commit(a, "b", "{}", NULL, 0, ACTA_HUMAN, NULL);
        LAW("L1.3 now advances with the visible present",
            acta_now(a) == 2);
        acta_undo(a);
        LAW("L1.4 undo moves now back (one clock, cursor-scoped)",
            acta_now(a) == 1);
        acta_close(a);
    }

    /* ============ L3: behaviors ============ */
    {
        acta *a = acta_open("t");
        acta_behavior *b = acta_behavior_new(a, "wave", saw, NULL);
        double v1, v2;
        size_t before = acta_len(a);
        v1 = acta_behavior_sample(b);
        v2 = acta_behavior_sample(b);
        LAW("L3.1 sampling writes no entry", acta_len(a) == before);
        LAW("L3.2 same tick, same value (purity)", v1 == v2);
        LAW("L3.3 the value is the tick's function (t%7)",
            v1 == (double)(acta_now(a) % 7));
        {
            count_ctx cc = { "behavior.commit", 0 };
            acta_seq s = acta_behavior_commit(b, 4.0);
            acta_fold(a, count_kind, &cc);
            LAW("L3.4 commit writes exactly one behavior.commit",
                s != 0 && cc.n == 1);
            LAW("L3.5 the commit names the behavior and value",
                strstr(acta_at(a, s)->payload, "\"name\":\"wave\"") &&
                strstr(acta_at(a, s)->payload, "4"));
        }
        acta_close(a);
    }

    /* ============ L5 + L4: presentation, serialization, trace ============ */
    {
        acta *a = acta_open("counter");
        acta_node *root, *label, *btn;
        acta_seq f1;
        const acta_trace *t;
        const char *ser1, *ser2;

        root = acta_frame_begin(a);
        label = acta_node_child(root, "label", "count");
        acta_node_text(label, "0");
        acta_node_value(label, 0);
        btn = acta_node_child(root, "button", "inc");
        acta_node_text(btn, "+1");
        acta_node_rect(btn, 0, 0, 20, 10);
        f1 = acta_frame_end(a);

        LAW("L5.1 frame_end commits exactly one present.frame entry",
            acta_at(a, f1) != NULL &&
            strcmp(acta_at(a, f1)->kind, "present.frame") == 0);

        ser1 = acta_serialize(a);
        LAW("L5.2 serialize is byte-identical to the frame entry's "
            "payload (one render, no drift)",
            strcmp(ser1, acta_at(a, f1)->payload) == 0);
        LAW("L5.3 the tree carries typed identity paths",
            strstr(ser1, "\"name\":\"inc\"") &&
            strstr(ser1, "\"rect\""));

        /* same tree again: the repair touches nothing */
        root = acta_frame_begin(a);
        label = acta_node_child(root, "label", "count");
        acta_node_text(label, "0");
        acta_node_value(label, 0);
        btn = acta_node_child(root, "button", "inc");
        acta_node_text(btn, "+1");
        acta_node_rect(btn, 0, 0, 20, 10);
        f1 = acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.1 identical frame: added == removed == changed == 0",
            t->added == 0 && t->removed == 0 && t->changed == 0);
        LAW("L4.2 the readout counts the nodes",
            t->nodes == 3 && t->depth == 2);
        ser2 = acta_serialize(a);
        LAW("L5.4 same tree, identical tree section bytes",
            strcmp(tree_section(ser1), tree_section(ser2)) == 0);
        LAW("L5.5 the trace is ledger-first-class: embedded in the "
            "frame entry's payload",
            strstr(ser2, "\"trace\":") &&
            strstr(ser2, "\"sampled\":0"));

        /* changed frame: exactly one changed node */
        root = acta_frame_begin(a);
        label = acta_node_child(root, "label", "count");
        acta_node_text(label, "1");
        acta_node_value(label, 1);
        btn = acta_node_child(root, "button", "inc");
        acta_node_text(btn, "+1");
        acta_node_rect(btn, 0, 0, 20, 10);
        acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.3 one changed node is reported as exactly one",
            t->changed == 1 && t->added == 0 && t->removed == 0);

        /* add + remove */
        root = acta_frame_begin(a);
        label = acta_node_child(root, "label", "count");
        acta_node_text(label, "1");
        acta_node_value(label, 1);
        btn = acta_node_child(root, "button", "inc");
        acta_node_text(btn, "+1");
        acta_node_rect(btn, 0, 0, 20, 10);
        acta_node_child(root, "label", "hint");
        acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.4 added nodes counted",
            t->added == 1 && t->removed == 0 && t->changed == 0);

        /* hit */
        {
            const acta_node *h = acta_hit(a, 10, 5);
            LAW("L5.6 typed hit: the point lands on the button",
                h && strcmp(acta_node_path(h), "/counter/inc") == 0);
            LAW("L5.7 miss is NULL", acta_hit(a, 50, 50) == NULL);
        }

        /* identity survives rebuild */
        {
            const acta_node *h;
            root = acta_frame_begin(a);
            label = acta_node_child(root, "label", "count");
            acta_node_text(label, "1");
            acta_node_value(label, 1);
            btn = acta_node_child(root, "button", "inc");
            acta_node_text(btn, "+1");
            acta_node_rect(btn, 0, 0, 20, 10);
            acta_frame_end(a);
            h = acta_hit(a, 10, 5);
            LAW("L5.8 identity is the path: it survives rebuilds",
                h && strcmp(acta_node_path(h), "/counter/inc") == 0);
        }

        /* sampling within a frame feeds the trace readout */
        {
            acta_behavior *b = acta_behavior_new(a, "wave", saw, NULL);
            root = acta_frame_begin(a);
            label = acta_node_child(root, "label", "count");
            acta_node_text(label, "1");
            acta_node_value(label, 1);
            btn = acta_node_child(root, "button", "inc");
            acta_node_text(btn, "+1");
            acta_node_rect(btn, 0, 0, 20, 10);
            (void)acta_behavior_sample(b);
            (void)acta_behavior_sample(b);
            acta_frame_end(a);
            t = acta_trace_last(a);
            LAW("L4.5 behavior samples are counted in the readout",
                t->sampled == 2);
        }
        acta_close(a);
    }

    /* ============ L6: interactors + typed commands ============ */
    {
        acta *a = acta_open("t");
        static const acta_transition press_table[] = {
            { "press",   "idle",    "press.begin",   "pressed" },
            { "release", "pressed", "press.commit",  "idle"    },
            { "cancel",  "pressed", "press.cancel",  "idle"    },
        };
        acta_interactor *m = acta_interactor_new(a, "press", "idle",
                                                 press_table, 3);
        acta_seq e1, e2;
        counter_state st = { 0, 0 };

        /* unmounted: zero work */
        LAW("L6.1 dispatch on an unmounted object: no entry",
            acta_dispatch(a, m, "press", "/t/btn") == 0);

        acta_mount(a, m, "/t/btn");
        acta_mount(a, m, "/t/btn");           /* idempotent */
        e1 = acta_dispatch(a, m, "press", "/t/btn");
        LAW("L6.2 mounted + transition: exactly one entry",
            e1 != 0 && acta_at(a, e1) != NULL &&
            strcmp(acta_at(a, e1)->kind, "press.begin") == 0);

        /* the machine moved: 'press' again has no idle transition */
        LAW("L6.3 no transition from the new state: no entry",
            acta_dispatch(a, m, "press", "/t/btn") == 0);

        /* state is a fold: undo rolls the machine back */
        acta_undo(a);
        e2 = acta_dispatch(a, m, "press", "/t/btn");
        LAW("L6.4 the machine's state is a fold: undo rewound it "
            "(idle→press fires again)",
            e2 != 0 && strcmp(acta_at(a, e2)->kind, "press.begin") == 0);

        /* unmount stops the machine */
        acta_unmount(a, m, "/t/btn");
        LAW("L6.5 unmounted again: zero work",
            acta_dispatch(a, m, "press", "/t/btn") == 0);

        /* typed command */
        e1 = acta_command(a, "/t/btn", "activate", 10, 5);
        acta_commit(a, "count.inc", "{}", &e1, 1, ACTA_HUMAN, NULL);
        memset(&st, 0, sizeof(st));
        acta_fold(a, counter_fold, &st);
        LAW("L6.6 a click is a typed command on a named object",
            e1 != 0 && st.count == 1 && st.last_cmd == e1 &&
            strcmp(acta_at(a, e1)->kind, "act.command") == 0);
        {
            acta_seq chain[4];
            size_t n = acta_why(a, (acta_seq)acta_len(a), chain, 4);
            LAW("L6.7 the increment justifies itself by its command",
                n == 2 && chain[1] == e1);
        }
        acta_close(a);
    }

    /* ============ L7: the commitment protocol ============ */
    {
        acta *a = acta_open("t");
        acta_protocol *p = acta_protocol_open(a, "save", "persist");
        acta_seq open_seq = 1, comp;
        LAW("L7.1 open writes one entry and is visibly open",
            acta_len(a) == 1 && acta_protocol_is_open(p));

        comp = acta_protocol_complete(p, "{\"ok\":true}");
        LAW("L7.2 complete writes one entry closing the promise",
            comp == 2 && !acta_protocol_is_open(p));
        {
            acta_seq chain[4];
            size_t n = acta_why(a, comp, chain, 4);
            LAW("L7.3 the completion's justification names its promise",
                n == 2 && chain[1] == open_seq);
        }
        LAW("L7.4 double completion: no second entry",
            acta_protocol_complete(p, "{}") == 0);

        /* undo re-opens (state is a fold) */
        acta_undo(a);
        LAW("L7.5 undo re-opens the promise (fold, not flag)",
            acta_protocol_is_open(p));
        acta_redo(a);
        LAW("L7.6 redo re-closes it", !acta_protocol_is_open(p));

        /* cancel path on a fresh promise (opens at seq 3) */
        {
            acta_protocol *q = acta_protocol_open(a, "load", "read");
            acta_seq oq = 3;
            acta_seq c = acta_protocol_cancel(q, "user");
            LAW("L7.7 cancel closes; its justification names the open",
                c != 0 && !acta_protocol_is_open(q) &&
                acta_at(a, c)->njust == 1 &&
                acta_at(a, c)->just[0] == oq);
        }
        acta_close(a);
    }

    /* ============ L8: the constants and the ladder ============ */
    {
        LAW("L8.1 constants match the cited values",
            ACTA_CONSTANTS.cycle_ms == 70 &&
            ACTA_CONSTANTS.perceptual_ms == 100 &&
            ACTA_CONSTANTS.motor_ms == 70 &&
            ACTA_CONSTANTS.attention_ms == 7000 &&
            ACTA_CONSTANTS.wm_chunks == 4 &&
            ACTA_CONSTANTS.human_bits_per_sec == 10);
        LAW("L8.2 the ladder: within budget is FULL",
            acta_budget_decide(100, 90) == ACTA_LOD_FULL);
        LAW("L8.3 2x is REDUCED, 4x is SKELETAL",
            acta_budget_decide(100, 150) == ACTA_LOD_REDUCED &&
            acta_budget_decide(100, 350) == ACTA_LOD_SKELETAL);
        LAW("L8.4 beyond 4x is STALE",
            acta_budget_decide(100, 500) == ACTA_LOD_STALE);
    }

    /* ============ L5 (cont.): the pixel channel (ADR-0099) ============ */
    {
        acta *a = acta_open("raster");
        acta_node *root, *panel, *overlay, *longbox, *badcol;
        acta_raster *r1, *r2;
        const acta_node *h;
        int x, y, same;

        /* one frame, every declared-visual shape the channel knows */
        root = acta_frame_begin(a);
        acta_node_flag(root, "bg", "#F4F1EA");
        panel = acta_node_child(root, "panel", "p1");
        acta_node_rect(panel, 10, 10, 30, 20);
        acta_node_flag(panel, "bg", "#2E5E4E");
        acta_node_flag(panel, "fg", "#FFFFFF");
        acta_node_text(panel, "OK");
        overlay = acta_node_child(root, "overlay", "o1");
        acta_node_rect(overlay, 25, 18, 20, 10);
        acta_node_flag(overlay, "bg", "#8C3B2E");
        longbox = acta_node_child(root, "label", "long");
        acta_node_rect(longbox, 0, 40, 20, 16);
        acta_node_text(longbox, "OVERLONG");
        badcol = acta_node_child(root, "label", "bad");
        acta_node_rect(badcol, 50, 50, 8, 8);
        acta_node_flag(badcol, "bg", "red");   /* no '#': unparseable */
        acta_frame_end(a);

        r1 = acta_raster_new(60, 60);
        r2 = acta_raster_new(60, 60);
        LAW("L5.9 the raster exists with the declared extent",
            r1 && r2 && acta_raster_width(r1) == 60 &&
            acta_raster_height(r1) == 60);
        acta_raster_render(a, r1);

        LAW("L5.10 the canvas takes the root's declared bg; outside "
            "the raster reads the white default",
            acta_raster_pixel(r1, 2, 2) == 0x00F4F1EAu &&
            acta_raster_pixel(r1, 500, 500) == 0x00FFFFFFu);
        LAW("L5.11 a rect fills with its declared bg; an unparseable "
            "color counts as absent (the white default)",
            acta_raster_pixel(r1, 12, 28) == 0x002E5E4Eu &&
            acta_raster_pixel(r1, 52, 52) == 0x00FFFFFFu);
        /* 'O' at glyph origin (12,12): row 1 is 0x3C, column 2 lit */
        LAW("L5.12 text draws the 8x16 face in the declared fg",
            acta_raster_pixel(r1, 14, 13) == 0x00FFFFFFu);
        /* "OVERLONG" in a 20px box: ink inside, canvas past the edge */
        LAW("L5.13 text clips to its node's own rect",
            acta_raster_pixel(r1, 4, 43) == 0x000000u &&
            acta_raster_pixel(r1, 21, 45) == 0x00F4F1EAu);
        /* the overlay (later in walk order) wins the overlap */
        LAW("L5.14 paint order: later nodes paint over earlier ones",
            acta_raster_pixel(r1, 30, 22) == 0x008C3B2Eu);
        h = acta_hit(a, 30, 22);
        LAW("L5.15 what you can hit is what you can see: the hit at "
            "the overlap returns the node whose color the pixel shows",
            h && strcmp(acta_node_path(h), "/raster/o1") == 0 &&
            acta_raster_pixel(r1, 30, 22) == 0x008C3B2Eu);

        acta_raster_render(a, r2);
        same = 1;
        for (y = 0; y < 60 && same; y++)
            for (x = 0; x < 60; x++)
                if (acta_raster_pixel(r1, x, y) !=
                    acta_raster_pixel(r2, x, y)) { same = 0; break; }
        LAW("L5.16 two renders of one frame are pixel-identical "
            "(the channel's determinism)", same);

        /* rebuild the identical tree: new frame entry, same pixels */
        root = acta_frame_begin(a);
        acta_node_flag(root, "bg", "#F4F1EA");
        panel = acta_node_child(root, "panel", "p1");
        acta_node_rect(panel, 10, 10, 30, 20);
        acta_node_flag(panel, "bg", "#2E5E4E");
        acta_node_flag(panel, "fg", "#FFFFFF");
        acta_node_text(panel, "OK");
        overlay = acta_node_child(root, "overlay", "o1");
        acta_node_rect(overlay, 25, 18, 20, 10);
        acta_node_flag(overlay, "bg", "#8C3B2E");
        longbox = acta_node_child(root, "label", "long");
        acta_node_rect(longbox, 0, 40, 20, 16);
        acta_node_text(longbox, "OVERLONG");
        badcol = acta_node_child(root, "label", "bad");
        acta_node_rect(badcol, 50, 50, 8, 8);
        acta_node_flag(badcol, "bg", "red");
        acta_frame_end(a);
        acta_raster_render(a, r1);
        same = 1;
        for (y = 0; y < 60 && same; y++)
            for (x = 0; x < 60; x++)
                if (acta_raster_pixel(r1, x, y) !=
                    acta_raster_pixel(r2, x, y)) { same = 0; break; }
        LAW("L5.17 a rebuilt identical frame renders identical pixels",
            same);

        /* the BMP: same raster, two writes, byte-identical files */
        {
            static unsigned char ba[20000], bb[20000];
            size_t na = 0, nb = 0;
            FILE *fa, *fb;
            int ok = 0;
            if (acta_raster_write_bmp(r1, "acta_law_raster_a.bmp") == 0 &&
                acta_raster_write_bmp(r1, "acta_law_raster_b.bmp") == 0) {
                fa = fopen("acta_law_raster_a.bmp", "rb");
                fb = fopen("acta_law_raster_b.bmp", "rb");
                if (fa && fb) {
                    na = fread(ba, 1, sizeof(ba), fa);
                    nb = fread(bb, 1, sizeof(bb), fb);
                    fclose(fa); fclose(fb);
                    /* 60x60x3 padded to 180/row + 54 header */
                    ok = na == nb && na == 54u + 180u * 60u &&
                         memcmp(ba, bb, na) == 0;
                }
            }
            remove("acta_law_raster_a.bmp");
            remove("acta_law_raster_b.bmp");
            LAW("L5.18 the BMP is deterministic bytes (two writes "
                "byte-identical, size = 54 + padded rows)", ok);
        }

        acta_raster_free(r1);
        acta_raster_free(r2);
        acta_close(a);
    }

    /* ============ the master law: determinism ============ */
    {
        acta *x = acta_open("replay"), *y = acta_open("replay");
        acta_behavior *bx, *by;
        int s;
        const char *dx, *dy;

        bx = acta_behavior_new(x, "wave", saw, NULL);
        by = acta_behavior_new(y, "wave", saw, NULL);
        for (s = 0; s < 2; s++) {           /* the SAME script twice */
            acta *t = s ? y : x;
            acta_node *r = acta_frame_begin(t);
            acta_node *l = acta_node_child(r, "label", "count");
            acta_node_text(l, "0");
            acta_node_value(l, 0);
            (void)acta_frame_end(t);
            acta_commit(t, "count.inc", "{}", NULL, 0,
                        ACTA_HUMAN, NULL);
        }
        (void)acta_behavior_commit(bx, 3.0);
        (void)acta_behavior_commit(by, 3.0);
        (void)acta_command(x, "/replay/btn", "activate", 1, 2);
        (void)acta_command(y, "/replay/btn", "activate", 1, 2);

        dx = acta_dump(x);
        dy = acta_dump(y);
        LAW("M.1 the master law: identical canonical dumps "
            "(wall_ms excluded by contract)",
            strcmp(dx, dy) == 0);
        LAW("M.2 the dump contains no wall time field",
            strstr(dx, "wall") == NULL);
        acta_close(x);
        acta_close(y);
    }

    printf("\n%d/%d laws verified\n", g_pass, g_pass + g_fail);
    if (g_fail == 0) printf("ALL LAWS VERIFIED\n");
    return g_fail == 0 ? 0 : 1;
}
