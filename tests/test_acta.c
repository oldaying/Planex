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

/* the battery's own strdup (checkpoint texts must outlive the
 * kernel's reused borrowed buffers) */
static char *dup_str(const char *s)
{
    size_t n = strlen(s) + 1;
    char *d = (char *)malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

/* ---- the world session's shared fixtures (ADR-0114) ---------------- */

/* a rect that locks: "move"/"lock" afforded while unlocked, "unlock"
 * while locked (availability is a function of the fields text) */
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

/* a tiny JSON number extractor (the battery's own; the kernel
 * never parses numbers) */
static double json_num(const char *json, const char *key)
{
    char pat[24];
    char *hit;
    int sn = snprintf(pat, sizeof(pat), "\"%s\":", key);
    if (sn <= 0 || (size_t)sn >= sizeof(pat)) return -999.0;
    hit = strstr((char *)json, pat);
    if (!hit) return -999.0;
    return strtod(hit + sn, NULL);
}

static char *dup_cstr(const char *s)
{
    size_t n = strlen(s);
    char *out = (char *)malloc(n + 1);
    if (out) memcpy(out, s, n + 1);
    return out;
}

/* derive contexts: an object reader, a derived reader, an
 * enumerator — each counting its own evaluations */
typedef struct { int evals; acta_obj_id id; const char *of; } dctx;

static double d_obj(void *ctx, acta_read *r)
{
    dctx *d = (dctx *)ctx;
    const char *f = acta_read_fields(r, d->id);
    d->evals++;
    return f ? json_num(f, "x") : -999.0;
}
static double d_derived(void *ctx, acta_read *r)
{
    dctx *d = (dctx *)ctx;
    d->evals++;
    return acta_read_derive(r, d->of) * 2.0;
}
static double d_count(void *ctx, acta_read *r)
{
    dctx *d = (dctx *)ctx;
    acta_obj_id ids[32];
    d->evals++;
    return (double)acta_read_each(r, ids, 32);
}
static double d_cyc_a(void *ctx, acta_read *r)
{
    (void)ctx;
    return acta_read_derive(r, "cyc-b");
}
static double d_cyc_b(void *ctx, acta_read *r)
{
    (void)ctx;
    return acta_read_derive(r, "cyc-a");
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

    /* ============ L2 (cont.): the closure-aware guard (ADR-0104) ============ */
    {
        acta *a = acta_open("guard5");
        acta_protocol *p, *q, *r;
        acta_seq f;

        /* a CLOSED promise folds whole: open + closure inside the
         * window, the floor advances past both */
        (void)acta_commit(a, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);                       /* 1 */
        p = acta_protocol_open(a, "save", "persist");              /* 2 */
        (void)acta_protocol_complete(p, "{\"ok\":true}");          /* 3 */
        (void)acta_commit(a, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);                       /* 4 */
        f = acta_compact(a, 0, NULL, NULL);
        LAW("L2.38 a closed promise folds WHOLE (open + closure "
            "inside the window): the floor advances, the promise "
            "answers closed, and neither step may run again",
            f == 4 && acta_floor(a) == 4 &&
            !acta_protocol_is_open(p) &&
            acta_protocol_complete(p, "{}") == 0 &&
            acta_protocol_cancel(p, "x") == 0);

        /* the split refusal: open inside the window, closure live */
        q = acta_protocol_open(a, "late", "x");                     /* 5 */
        (void)acta_protocol_complete(q, "{}");                      /* 6 */
        (void)acta_commit(a, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);                        /* 7 */
        (void)acta_commit(a, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);                        /* 8 */
        LAW("L2.39 a promise that would fold SPLIT is refused (the "
            "lifecycle is atomic or the fold waits)",
            acta_compact(a, 3, NULL, NULL) == -1 &&   /* floor 5: the
                                              * open folds, the
                                              * closure (6) stays */
            acta_floor(a) == 4);
        f = acta_compact(a, 2, NULL, NULL);
        LAW("L2.40 ...and folds whole when the window covers the "
            "closure (floor 6); the folded lifecycle is atomic — "
            "undo at the epoch does not resurrect it",
            f == 6 && acta_floor(a) == 6 &&
            !acta_protocol_is_open(q) &&
            acta_undo(a) == 7 && acta_undo(a) == 6 &&   /* the floor */
            acta_undo(a) == 0 &&                        /* no deeper */
            !acta_protocol_is_open(q));
        while (acta_can_redo(a)) acta_redo(a);          /* head 8 */

        /* the still-open refusal, kept from ADR-0100 */
        r = acta_protocol_open(a, "hold", "x");                     /* 9 */
        LAW("L2.41 a visibly OPEN promise's open entry still refuses "
            "the fold (ADR-0100's stance, kept)",
            acta_compact(a, 0, NULL, NULL) == -1 &&
            acta_floor(a) == 6);
        (void)acta_protocol_complete(r, "{}");                      /* 10 */
        f = acta_compact(a, 0, NULL, NULL);
        LAW("L2.41b the same promise folds whole once closed",
            f == 10 && acta_floor(a) == 10 &&
            !acta_protocol_is_open(r) &&
            !acta_protocol_is_open(p) &&
            !acta_protocol_is_open(q));
        acta_close(a);
    }

    /* ============ L2 (cont.): the certified checkpoint (ADR-0107) ============ */
    {
        acta *a = acta_open("certify");
        acta *r, *b;
        acta_interactor *m;
        acta_protocol *p1;
        static const acta_transition click_table[] = {
            { "press",   "idle",    "press.begin", "pressed" },
            { "release", "pressed", "press.end",   "idle"    },
        };
        char *d1, *d2, *seg = NULL, *stitch;
        const char *rec, *dp;
        char *ra;
        size_t seg_len;
        acta_seq f;

        /* the machinery the digest reads: an interactor in a
         * non-initial state, one open promise, one closed promise */
        m = acta_interactor_new(a, "press", "idle", click_table, 2);
        acta_mount(a, m, "/x");
        (void)acta_commit(a, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);                        /* 1 */
        p1 = acta_protocol_open(a, "save", "persist");              /* 2 */
        (void)acta_protocol_complete(p1, "{\"ok\":true}");          /* 3 */
        (void)acta_commit(a, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);                        /* 4 */
        (void)acta_protocol_open(a, "fetch", "data");                /* 5 */
        (void)acta_dispatch(a, m, "press", "/x");                   /* 6 */

        d1 = acta_checkpoint(a);
        d2 = acta_checkpoint(a);
        LAW("L2.42 the digest is a pure function of the visible "
            "state: same state, same canonical text; the shape is "
            "exactly the kernel's own folds (machines sorted by "
            "name, protocols as name/identity/openness rows, the "
            "cursor, and NO fold field)",
            d1 && d2 && strcmp(d1, d2) == 0 &&
            strcmp(d1,
                   "{\"cursor\":6,\"machines\":{\"press\":\"pressed\"},"
                   "\"protocols\":[[\"fetch\",5,\"open\"],"
                   "[\"save\",2,\"closed\"]]}") == 0);
        free(d2);

        /* registration order is not digest input: a restored twin
         * (a's own dump, still uncompacted) with the machinery
         * re-attached in the OPPOSITE order digests identically */
        b = acta_open("certify-b");
        (void)acta_restore(b, acta_dump(a));
        (void)acta_protocol_adopt(b, 5);      /* fetch — FIRST on b */
        (void)acta_protocol_adopt(b, 2);      /* save  — second */
        {
            static const acta_transition click2[] = {
                { "press", "idle", "press.begin", "pressed" },
            };
            (void)acta_interactor_new(b, "press", "idle", click2, 1);
        }
        d2 = acta_checkpoint(b);
        LAW("L2.43 the digest is a function of the STATE, not of "
            "registration or adoption order (the restored twin with "
            "the machinery re-attached in the opposite order "
            "digests identically)",
            d2 && strcmp(d1, d2) == 0);
        free(d2);
        acta_close(b);
        free(d1);

        /* the certified fold itself: the digest recorded at fold
         * time survives the fold unchanged (the guards keep every
         * input invariant) — the compaction law, CHECKED */
        f = acta_compact_k(a, 2, &seg);
        rec = acta_checkpoint_recorded(a);
        d1 = acta_checkpoint(a);
        LAW("L2.44 the certified fold: compact_k records the "
            "pre-fold digest, the floor advances, and the "
            "recomputed digest still equals the record — the "
            "compaction law, checked not trusted (certified() "
            "answers true)",
            f == 4 && acta_floor(a) == 4 &&
            rec && d1 && strcmp(rec, d1) == 0 &&
            acta_checkpoint_certified(a));
        free(d1);
        /* capture the record's text through a FRESH call — the
         * certified() above re-ran recorded() and reused its
         * buffer, so `rec` itself may already be dangling (the
         * borrowed-buffer discipline, learned the hard way) */
        d1 = dup_str(acta_checkpoint_recorded(a));

        /* moving on: one more act past the folded state and the
         * record no longer describes the visible state */
        (void)acta_commit(a, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);                        /* 7 */
        LAW("L2.45 a session that commits past the fold decertifies "
            "honestly (the record still names the folded state; "
            "certified() answers false — the claim expired, it did "
            "not silently follow)",
            strcmp(acta_checkpoint_recorded(a), d1) == 0 &&
            !acta_checkpoint_certified(a));
        (void)acta_undo(a);                                       /* cursor 6 */
        LAW("L2.46 undo back to the folded state re-certifies (the "
            "digest sees the cursor; the record describes cursor 6 "
            "and so does the session again)",
            acta_checkpoint_certified(a));

        /* the declined and caller-supplied checkpoints are not
         * kernel claims: nothing recorded, nothing certified */
        {
            acta *c = acta_open("certify-c");
            acta_protocol *pc;
            (void)acta_commit(c, "x", "{}", NULL, 0, ACTA_HUMAN, NULL);
            pc = acta_protocol_open(c, "s", "t");
            (void)acta_protocol_complete(pc, "{}");
            f = acta_compact(c, 0, NULL, NULL);
            LAW("L2.47 a declined checkpoint records no kernel "
                "claim (recorded NULL) and is certified by nobody",
                f == 3 &&
                acta_checkpoint_recorded(c) == NULL &&
                !acta_checkpoint_certified(c));
            /* re-fold with a caller text on the same session: the
             * marker merges (re-compaction), the caller's text is
             * readable back, certification stays honestly false */
            (void)acta_commit(c, "y", "{}", NULL, 0, ACTA_HUMAN, NULL);
            f = acta_compact(c, 0, "{\"app\":\"arbitrary\"}", NULL);
            LAW("L2.47b the caller-supplied checkpoint rides the "
                "marker verbatim (readable back) and is never "
                "certified as a kernel digest",
                f == 4 &&
                acta_checkpoint_recorded(c) &&
                strcmp(acta_checkpoint_recorded(c),
                       "{\"app\":\"arbitrary\"}") == 0 &&
                !acta_checkpoint_certified(c));
            acta_close(c);
        }

        /* the end-to-end audit story: the archive the fold handed
         * off + the dump's live tail restores to a session whose
         * digest equals the record — the kernel vouches for its own
         * checkpoint across the whole handoff */
        r = acta_open("certify-r");
        /* the dump at cursor 6 is the epoch line + live [5..6];
         * the segment covers [1..4] — stitch = the full history */
        dp = acta_dump(a);
        while (*dp && *dp != '\n') dp++;       /* skip the epoch line */
        if (*dp) dp++;
        seg_len = seg ? strlen(seg) : 0;
        stitch = (char *)malloc(seg_len + strlen(dp) + 1);
        if (stitch) {
            strcpy(stitch, seg ? seg : "");
            strcat(stitch, dp);
            (void)acta_restore(r, stitch);
            (void)acta_protocol_adopt(r, 5);      /* fetch, open */
            (void)acta_protocol_adopt(r, 2);      /* save, closed */
            {
                static const acta_transition click3[] = {
                    { "press", "idle", "press.begin", "pressed" },
                };
                (void)acta_interactor_new(r, "press", "idle",
                                          click3, 1);
            }
            ra = acta_checkpoint(r);
            LAW("L2.48 the certification survives the handoff: the "
                "stitched archive (the fold's segment + the dump's "
                "live tail) restores a session whose digest, with "
                "the machinery re-attached, equals the epoch's "
                "record — the kernel vouches for its own checkpoint "
                "end-to-end",
                ra && strcmp(ra, d1) == 0);
            free(ra);
            free(stitch);
        }
        free(d1);
        free(seg);
        acta_close(r);
        acta_close(a);
    }

    /* ============ L2 (cont.): restore (ADR-0103) ============ */
    {
        acta *a = acta_open("persist");
        acta *b, *c, *d;
        acta_interactor *m1, *m2;
        static const acta_transition click_table[] = {
            { "press",   "idle",    "press.begin", "pressed" },
            { "release", "pressed", "press.end",   "idle"    },
        };
        const char *dp;
        char *arch, *epoch_dump, *stitch;
        acta_seq scmd, strans, srel, s;
        long n;

        /* a session whose history exercises every committer shape:
         * plain acts, a frame, a justified act, a typed command, a
         * machine transition, a protocol step (7 entries) */
        (void)acta_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                          ACTA_HUMAN, NULL);                       /* 1 */
        (void)acta_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                          ACTA_HUMAN, NULL);                       /* 2 */
        {
            acta_node *r = acta_frame_begin(a);
            acta_node *l = acta_node_child(r, "label", "count");
            acta_node_text(l, "2");
            (void)acta_frame_end(a);                               /* 3 */
        }
        {
            acta_seq two = 2;
            (void)acta_commit(a, "note", "x", &two, 1,
                              ACTA_MACHINE, NULL);                 /* 4 */
        }
        scmd = acta_command(a, "/persist/btn", "activate", 3, 4);  /* 5 */
        m1 = acta_interactor_new(a, "press", "idle", click_table, 2);
        acta_mount(a, m1, "/persist/btn");
        strans = acta_dispatch(a, m1, "press", "/persist/btn");    /* 6 */
        (void)acta_protocol_open(a, "save", "persist");            /* 7 */

        dp = acta_dump(a);
        arch = (char *)malloc(strlen(dp) + 1);
        strcpy(arch, dp);            /* owned copy: the dump buffer
                                      * is rebuilt by later calls */

        /* the positive: a fresh session replays the whole archive
         * through the single gate */
        b = acta_open("persist");
        n = acta_restore(b, arch);
        LAW("L2.23 restore replays a full archive into a fresh "
            "session (count, head, dense seqs)",
            n == 7 && acta_len(b) == 7 && acta_head(b) == 7 &&
            acta_at(b, 1) != NULL &&
            strcmp(acta_at(b, 1)->kind, "count.inc") == 0 &&
            strcmp(acta_at(b, 7)->kind, "protocol.open") == 0);

        /* the persistence law: dump . restore = identity */
        LAW("L2.24 the persistence law: dump(restore(archive)) is "
            "byte-identical to the archive text",
            strcmp(acta_dump(b), arch) == 0);

        /* the typed header is rebuilt from the payload — the
         * writers' inverse table */
        LAW("L2.25 the typed header is reconstructed (dispatch's "
            "four fields, the command's object, the protocol's name)",
            acta_at(b, strans) != NULL &&
            acta_at(b, strans)->meta.machine != NULL &&
            strcmp(acta_at(b, strans)->meta.machine, "press") == 0 &&
            acta_at(b, strans)->meta.on != NULL &&
            strcmp(acta_at(b, strans)->meta.on, "/persist/btn") == 0 &&
            acta_at(b, strans)->meta.from != NULL &&
            strcmp(acta_at(b, strans)->meta.from, "idle") == 0 &&
            acta_at(b, strans)->meta.to != NULL &&
            strcmp(acta_at(b, strans)->meta.to, "pressed") == 0 &&
            acta_at(b, scmd)->meta.machine == NULL &&
            acta_at(b, scmd)->meta.on != NULL &&
            strcmp(acta_at(b, scmd)->meta.on, "/persist/btn") == 0 &&
            acta_at(b, 7)->meta.machine != NULL &&
            strcmp(acta_at(b, 7)->meta.machine, "save") == 0);

        /* the machine fold survives: re-mount the same table on the
         * restored session and the NEXT transition starts from the
         * restored state (the fold is the state) */
        m2 = acta_interactor_new(b, "press", "idle", click_table, 2);
        acta_mount(b, m2, "/persist/btn");
        srel = acta_dispatch(b, m2, "release", "/persist/btn");    /* 8 */
        LAW("L2.26 the machine fold survives restore: the follow-on "
            "transition starts from the restored state",
            srel == 8 && acta_at(b, srel) != NULL &&
            acta_at(b, srel)->meta.from != NULL &&
            strcmp(acta_at(b, srel)->meta.from, "pressed") == 0);

        /* undo/redo over the restored prefix (a restored entry is a
         * real entry, not a second-class record) */
        {
            int ok = 1;
            /* acta_undo's 0 return is the floor's boundary signal,
             * not a failure (floor 0 here: the LAST undo returns
             * the cursor it landed on) */
            while (acta_can_undo(b)) (void)acta_undo(b);
            if (acta_now(b) != 0) ok = 0;      /* floor 0: full depth */
            while (acta_can_redo(b)) acta_redo(b);
            if (acta_now(b) != 8) ok = 0;
            LAW("L2.27 the restored prefix is fully undoable and "
                "redoable (real entries, full depth)", ok);
        }

        /* the refusals: identity honesty, the clock, the epoch */
        c = acta_open("refuse");
        LAW("L2.28 restore refuses a first seq that is not head+1 "
            "(a foreign history; nothing applied)",
            acta_restore(c,
                "2|2|human|count.inc|just=[]|{}\n") == -1 &&
            acta_len(c) == 0 &&
            acta_restore(c,
                "1|1|human|count.inc|just=[]|{}\n"
                "3|3|human|count.inc|just=[]|{}\n") == -1 &&
            acta_len(c) == 0);
        LAW("L2.29 restore refuses a forged tick (L1: no second "
            "clock; nothing applied)",
            acta_restore(c,
                "1|2|human|count.inc|just=[]|{}\n") == -1 &&
            acta_len(c) == 0);
        LAW("L2.30 restore refuses malformed lines (bad actor, "
            "broken just list; nothing applied)",
            acta_restore(c,
                "1|1|cat|count.inc|just=[]|{}\n") == -1 &&
            acta_restore(c,
                "1|1|human|count.inc|just=[2]|{}\n") == -1 &&
            acta_restore(c,
                "1|1|human|count.inc|just=[1,]|{}\n") == -1 &&
            acta_len(c) == 0);
        /* atomicity: a valid prefix followed by a bad line restores
         * NOTHING (whole-archive-or-nothing) */
        LAW("L2.31 restore is atomic: a valid prefix + a bad line "
            "leaves the session untouched",
            acta_restore(c,
                "1|1|human|count.inc|just=[]|{}\n"
                "2|2|human|count.inc|just=[]|{}\n"
                "garbage\n") == -1 &&
            acta_len(c) == 0);

        /* restore requires the confirmed present, and the refusal
         * preserves the caller's live undo decision */
        d = acta_open("undone");
        (void)acta_commit(d, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);
        (void)acta_commit(d, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);
        (void)acta_undo(d);               /* cursor 1 < head 2 */
        LAW("L2.32 restore requires the confirmed present (an "
            "undone tail is the caller's live decision, kept intact)",
            acta_restore(d,
                "3|3|human|count.inc|just=[]|{}\n") == -1 &&
            acta_len(d) == 1 && acta_can_redo(d) &&
            acta_redo(d) == 2);
        acta_close(d);

        /* continuation: an archive may append to a NON-empty
         * session (start at head+1; justs may cite its past) */
        d = acta_open("cont");
        (void)acta_commit(d, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);
        (void)acta_commit(d, "count.inc", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);
        n = acta_restore(d,
            "3|3|human|count.inc|just=[]|{}\n"
            "4|4|machine|note|just=[2]|why\n");
        {
            acta_seq chain[4];
            size_t depth = acta_why(d, 4, chain, 4);
            LAW("L2.33 continuation: an archive starting at head+1 "
                "appends, and cross-boundary justs cite the "
                "session's own past",
                n == 2 && acta_len(d) == 4 && acta_head(d) == 4 &&
                acta_at(d, 4)->njust == 1 &&
                acta_at(d, 4)->just[0] == 2 &&
                depth == 2 && chain[0] == 4 && chain[1] == 2);
        }
        acta_close(d);

        /* the epoch refusal + the stitch recipe: compaction's
         * handed-out segment (1..5) + the compacted dump's live
         * tail rebuilds the whole uncompacted history */
        {
            char *seg = NULL;
            s = acta_compact(a, 2, NULL, &seg);   /* floor 5: machine
                                                   * at 6 and protocol
                                                   * at 7 stay live */
            dp = acta_dump(a);
            epoch_dump = (char *)malloc(strlen(dp) + 1);
            strcpy(epoch_dump, dp);
            LAW("L2.34 restore refuses the epoch line (a compacted DUMP "
                "is not a stitched ARCHIVE; seq 1 isolates the rule "
                "from the seq check)",
                s == 5 && seg != NULL &&
                acta_restore(c,
                    "1|1|machine|acta.compact|just=[]|{}\n") == -1 &&
                acta_len(c) == 0 &&
                acta_restore(c, epoch_dump) == -1 &&
                acta_len(c) == 0);
            {
                const char *tail = strchr(epoch_dump, '\n');
                tail = tail ? tail + 1 : "";
                stitch = (char *)malloc(strlen(seg) + strlen(tail) + 1);
                strcpy(stitch, seg);
                strcat(stitch, tail);
                d = acta_open("rebuild");
                n = acta_restore(d, stitch);
                LAW("L2.35 the stitch recipe: segments + the live tail "
                    "rebuild the uncompacted history (dump identical)",
                    n == 7 && acta_len(d) == 7 &&
                    strcmp(acta_dump(d), arch) == 0);
                acta_close(d);
                free(stitch);
                free(seg);
            }
        }
        free(epoch_dump);
        free(arch);
        acta_close(c);
        acta_close(b);
        acta_close(a);

        /* the gate's reserved-character guard: the dump stays a
         * total round-trip format */
        {
            acta *e = acta_open("guard");
            size_t len = acta_len(e);
            LAW("L2.36 the gate refuses kinds and payloads the "
                "medium cannot round-trip ('|' or newline in a "
                "kind, the reserved epoch kind, a newline payload)",
                acta_commit(e, "a|b", "{}", NULL, 0,
                            ACTA_HUMAN, NULL) == 0 &&
                acta_commit(e, "a\nb", "{}", NULL, 0,
                            ACTA_HUMAN, NULL) == 0 &&
                acta_commit(e, "acta.compact", "{}", NULL, 0,
                            ACTA_HUMAN, NULL) == 0 &&
                acta_commit(e, "ok", "line1\nline2", NULL, 0,
                            ACTA_HUMAN, NULL) == 0 &&
                acta_len(e) == len);
            LAW("L2.37 empty archive text is a no-op; NULL is a "
                "refusal",
                acta_restore(e, "") == 0 && acta_len(e) == len &&
                acta_restore(e, NULL) == -1);
            acta_close(e);
        }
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

    /* ============ L7 (cont.): adoption (ADR-0114) ============ */
    {
        acta *a = acta_open("adopt-src");
        acta *b;
        acta_protocol *q;
        const char *dp;
        char *arch;
        acta_seq oc;
        long n;

        /* the source session: one OPEN promise at seq 1, one act,
         * then the dump — the archive a restored session must be
         * able to CONTINUE */
        (void)acta_protocol_open(a, "save", "persist");             /* 1 */
        (void)acta_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                          ACTA_HUMAN, NULL);                        /* 2 */
        dp = acta_dump(a);
        arch = (char *)malloc(strlen(dp) + 1);
        strcpy(arch, dp);

        /* restore into a fresh session and ADOPT the promise */
        b = acta_open("adopt-dst");
        n = acta_restore(b, arch);
        q = acta_protocol_adopt(b, 1);
        LAW("L7.8 adoption re-attaches a restored promise: the "
            "handle answers open (the fold restore rebuilt IS the "
            "promise)",
            n == 2 && q != NULL && acta_protocol_is_open(q) &&
            strcmp(acta_at(b, 1)->kind, "protocol.open") == 0);

        /* while OPEN, the adopted handle participates in the guard:
         * the fold is refused (cursor == head, so the refusal is
         * the protocol guard's, not the confirmed-present check) */
        LAW("L7.9 an adopted OPEN promise's open entry refuses the "
            "fold (the handle is registered; the guard walks it)",
            acta_compact(b, 0, NULL, NULL) == -1 &&
            acta_floor(b) == 0);

        /* the adopted handle closes through the single gate */
        oc = acta_protocol_complete(q, "{\"ok\":true}");            /* 3 */
        LAW("L7.10 the adopted handle closes through the single gate "
            "(one entry, just = the ADOPTED open, the promise's name "
            "rides the closure payload)",
            oc == 3 && acta_at(b, 3)->njust == 1 &&
            acta_at(b, 3)->just[0] == 1 &&
            strstr(acta_at(b, 3)->payload, "\"name\":\"save\"") &&
            !acta_protocol_is_open(q));

        /* undo re-opens the adopted promise: the fold is the state,
         * adoption cached nothing */
        (void)acta_undo(b);
        LAW("L7.11 undo re-opens the ADOPTED promise (the fold, not "
            "the handle — adoption caches nothing)",
            acta_protocol_is_open(q));
        (void)acta_redo(b);

        /* closed and whole: the lifecycle folds (floor 3), and the
         * folded promise answers closed */
        {
            acta_seq f = acta_compact(b, 0, NULL, NULL);
            LAW("L7.12 the adopted promise folds whole once closed "
                "(floor 3, the lifecycle is one atom)",
                f == 3 && acta_floor(b) == 3 &&
                !acta_protocol_is_open(q) &&
                acta_protocol_complete(q, "{}") == 0);
        }

        /* the refusals: invisible seqs, wrong kinds, folded seqs
         * (the epoch answers as itself — the kind check IS the
         * epoch rule) */
        LAW("L7.13 adoption refuses what is not a visible "
            "protocol.open act (an invisible seq, a count.inc seq)",
            acta_protocol_adopt(b, 9) == NULL &&
            acta_protocol_adopt(b, 2) == NULL &&
            acta_protocol_adopt(b, 0) == NULL &&
            acta_protocol_adopt(b, -1) == NULL);
        LAW("L7.14 adoption of a folded promise refuses (the epoch "
            "answers as acta.compact; a folded lifecycle is atomic)",
            acta_protocol_adopt(b, 1) == NULL &&
            acta_protocol_adopt(b, 3) == NULL);

        /* double adoption: two lenses, same answers, one fold */
        {
            acta_protocol *r = acta_protocol_open(b, "twin", "x"); /* 4 */
            acta_protocol *s1 = acta_protocol_adopt(b, 4);
            acta_protocol *s2 = acta_protocol_adopt(b, 4);
            LAW("L7.15 adopting the same entry twice yields two "
                "handles with the same answers (the fold is the "
                "state; the handle is a lens)",
                r != NULL && s1 != NULL && s2 != NULL && s1 != s2 &&
                s1 != r && acta_protocol_is_open(s1) &&
                acta_protocol_is_open(s2));
            /* one closure closes both views (they look at one fold) */
            (void)acta_protocol_complete(s1, "{}");                /* 5 */
            LAW("L7.16 closing through one adopted lens closes the "
                "promise for every lens (one fold, many handles)",
                !acta_protocol_is_open(s2) &&
                acta_protocol_complete(s2, "{}") == 0);
        }

        acta_close(b);
        acta_close(a);
        free(arch);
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

    /* ============ L4 (cont.): the damage box (ADR-0106) ============ */
    {
        acta *a = acta_open("damage");
        acta_node *root, *n1, *n2;
        const acta_trace *t;

        /* frame 1: two rects — the damage is their union */
        root = acta_frame_begin(a);
        n1 = acta_node_child(root, "box", "a");
        acta_node_rect(n1, 5, 5, 10, 10);
        n2 = acta_node_child(root, "box", "b");
        acta_node_rect(n2, 40, 20, 8, 6);
        acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.6 the first frame's damage is the union of the "
            "added rects",
            t->has_damage && t->damage_x == 5.0 && t->damage_y == 5.0 &&
            t->damage_w == 43.0 && t->damage_h == 21.0);

        /* frame 2: 'a' moves, 'b' removed — the changed node owes
         * BOTH areas, the removed node owes its own */
        root = acta_frame_begin(a);
        n1 = acta_node_child(root, "box", "a");
        acta_node_rect(n1, 30, 2, 10, 10);
        acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.7 a changed node owes BOTH its old and its new "
            "area; a removed node owes its own",
            t->has_damage && t->changed == 1 && t->removed == 1 &&
            t->damage_x == 5.0 && t->damage_y == 2.0 &&
            t->damage_w == 43.0 && t->damage_h == 24.0);

        /* frame 3: identical — nothing owes ink */
        root = acta_frame_begin(a);
        n1 = acta_node_child(root, "box", "a");
        acta_node_rect(n1, 30, 2, 10, 10);
        acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.8 an identical frame owes nothing (has_damage false)",
            !t->has_damage && t->added == 0 && t->removed == 0 &&
            t->changed == 0);

        /* frame 4: a rectless label appears — no ink, no damage */
        root = acta_frame_begin(a);
        n1 = acta_node_child(root, "box", "a");
        acta_node_rect(n1, 30, 2, 10, 10);
        n1 = acta_node_child(root, "label", "t");
        acta_node_text(n1, "x");
        acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.9 a rectless node's change owes no ink (has_damage "
            "stays false)",
            !t->has_damage && t->added == 1);

        /* frame 5: a zero-extent rect appears — paints nothing,
         * owes nothing */
        root = acta_frame_begin(a);
        n1 = acta_node_child(root, "box", "a");
        acta_node_rect(n1, 30, 2, 10, 10);
        n1 = acta_node_child(root, "label", "t");
        acta_node_text(n1, "x");
        n2 = acta_node_child(root, "box", "z");
        acta_node_rect(n2, 0, 0, 0, 5);
        acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.10 a zero-extent rect paints nothing and owes "
            "nothing",
            !t->has_damage && t->added == 1);

        /* frame 6: the damage rides the frame entry's payload */
        root = acta_frame_begin(a);
        n1 = acta_node_child(root, "box", "a");
        acta_node_rect(n1, 30, 2, 10, 10);
        n1 = acta_node_child(root, "label", "t");
        acta_node_text(n1, "x");
        n2 = acta_node_child(root, "box", "z");
        acta_node_rect(n2, 0, 0, 0, 5);
        n2 = acta_node_child(root, "box", "c");
        acta_node_rect(n2, 7, 9, 3, 4);
        acta_frame_end(a);
        t = acta_trace_last(a);
        {
            const char *p = acta_at(a, acta_head(a))->payload;
            char want[160];      /* 4 x %.17g worst case + the key */
            snprintf(want, sizeof(want),
                     "\"damage\":[%.17g,%.17g,%.17g,%.17g]",
                     t->damage_x, t->damage_y, t->damage_w,
                     t->damage_h);
            LAW("L4.11 the damage rides the frame entry's payload "
                "(ledger-first-class like the rest of the readout)",
                t->has_damage && strstr(p, want) != NULL);
        }
        acta_close(a);
    }

    /* ============ L4 (cont.): the cursor-scoped readout (ADR-0108) ============ */
    {
        acta *a = acta_open("cursordiff");
        const acta_trace *t;
        acta_seq f1, f2, f3, f4;
        acta_node *root, *n;

        /* frame 1 @ seq 1: a label at x=0 */
        root = acta_frame_begin(a);
        n = acta_node_child(root, "label", "l");
        acta_node_rect(n, 0, 0, 40, 16);
        acta_node_text(n, "one");
        f1 = acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.12 the first frame's readout has no base (from 0, "
            "everything added)",
            f1 == 1 && t->from == 0 && t->added == 2 &&
            t->removed == 0 && t->changed == 0);

        /* an act, then frame 2 @ seq 3: the label moved to x=100 */
        (void)acta_commit(a, "app.act", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);                        /* 2 */
        root = acta_frame_begin(a);
        n = acta_node_child(root, "label", "l");
        acta_node_rect(n, 100, 0, 40, 16);
        acta_node_text(n, "one");
        f2 = acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.13 with no undo, the base is the previous frame "
            "(from == its seq, the moved node counts changed once)",
            f2 == 3 && t->from == 1 && t->changed == 1 &&
            t->added == 0 && t->removed == 0 &&
            t->has_damage && t->damage_x == 0.0 && t->damage_w == 140.0);

        /* THE A8 SCENARIO: undo the act (cursor 1, frame 2's entry
         * is in the invisible tail), then build frame 3. The
         * pre-ADR-0108 readout diffed against the last BUILT frame
         * (the pre-undo one — a build-pipeline metric); the
         * cursor-scoped readout diffs against the VISIBLE
         * prefix's last frame — frame 1 — and the readout's from
         * names it. */
        acta_undo(a);                                             /* cursor 1 */
        root = acta_frame_begin(a);
        n = acta_node_child(root, "label", "l");
        acta_node_rect(n, 0, 0, 40, 16);
        acta_node_text(n, "one");
        f3 = acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.14 after an undo, the readout is cursor-scoped: the "
            "diff base is the VISIBLE prefix's last frame (from == "
            "its seq), not the pre-undo build; a frame matching the "
            "visible state's own baseline owes NOTHING (added/"
            "removed/changed all zero, no damage)",
            f3 == 3 && t->from == 1 &&
            t->added == 0 && t->removed == 0 && t->changed == 0 &&
            !t->has_damage);

        /* the frame entry's justification cites the VISIBLE base
         * (the readout's claim and its citation agree) */
        {
            const acta_entry *e = acta_at(a, f3);
            LAW("L4.15 the frame entry's just names its readout's "
                "base (the citation is the from field)",
                e && e->njust == 1 && e->just[0] == 1);
        }

        /* redo restores the served base: undo past a frame, redo
         * back, build — the base is the redone frame again */
        acta_redo(a);                     /* cursor 2 */
        acta_redo(a);                     /* cursor 3: frame 3 visible */
        root = acta_frame_begin(a);
        n = acta_node_child(root, "label", "l");
        acta_node_rect(n, 100, 0, 40, 16);
        acta_node_text(n, "one");
        f4 = acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.16 redo re-serves the base: after undo + redo, the "
            "next frame diffs against the redone frame (from == its "
            "seq, the moved node changed once — the visible "
            "transition, described)",
            f4 == 4 && t->from == 3 && t->changed == 1 &&
            t->added == 0 && t->removed == 0);

        /* truncation kills the tail's tables: undo past BOTH frames
         * and commit a plain act — the tail entries die, their "
         * tables go with them, and the next frame's base is the "
         * oldest surviving frame */
        acta_undo(a);                                             /* cursor 3 */
        acta_undo(a);                                             /* cursor 2 */
        acta_undo(a);                                             /* cursor 1 */
        (void)acta_commit(a, "app.act2", "{}", NULL, 0,
                          ACTA_HUMAN, NULL);              /* seq 2: the
                                          * tail (frame@3) dies */
        root = acta_frame_begin(a);
        n = acta_node_child(root, "label", "l");
        acta_node_rect(n, 0, 0, 40, 16);
        acta_node_text(n, "one");
        (void)acta_frame_end(a);                                 /* seq 3 */
        t = acta_trace_last(a);
        LAW("L4.17 a truncated frame's table dies with it: after "
            "the tail is cut, the base falls back to the oldest "
            "SURVIVING frame (from == its seq), never a dangling "
            "key",
            t->from == 1);

        /* compaction folds frames like any entry: a frame inside
         * the fold is not a visible frame ever again (acta_at
         * answers the epoch), and its table retires — the next
         * frame after a total fold is a first-frame readout */
        {
            acta *c = acta_open("cursordiff-fold");
            acta_seq fr;
            (void)acta_commit(c, "x", "{}", NULL, 0, ACTA_HUMAN, NULL);
            root = acta_frame_begin(c);
            n = acta_node_child(root, "label", "l");
            acta_node_rect(n, 0, 0, 40, 16);
            acta_node_text(n, "one");
            fr = acta_frame_end(c);                              /* 2 */
            (void)acta_commit(c, "y", "{}", NULL, 0, ACTA_HUMAN, NULL);
            root = acta_frame_begin(c);
            n = acta_node_child(root, "label", "l");
            acta_node_rect(n, 0, 0, 40, 16);
            acta_node_text(n, "one");
            (void)acta_frame_end(c);                             /* 4 */
            (void)fr;
            /* fold everything: keep 0 */
            LAW("L4.18 a folded frame is never a base again (its "
                "table retires at the fold): the next frame is a "
                "first-frame readout (from 0, everything added) — "
                "the conservative, honest answer",
                acta_compact(c, 0, NULL, NULL) == 4 &&
                (root = acta_frame_begin(c),
                 n = acta_node_child(root, "label", "l"),
                 acta_node_rect(n, 0, 0, 40, 16),
                 acta_node_text(n, "one"),
                 (void)acta_frame_end(c),
                 t = acta_trace_last(c),
                 t->from == 0 && t->added == 2 && t->changed == 0));
            acta_close(c);
        }

        /* a restored twin has NO tables (restore replays payloads,
         * not derivations): its first frame is a first-frame
         * readout — over-wide, never under-wide (safe for the
         * damage-driven channel) */
        {
            acta *r = acta_open("cursordiff-restore");
            char *dump = dup_str(acta_dump(a));
            acta_restore(r, dump);
            free(dump);
            root = acta_frame_begin(r);
            n = acta_node_child(root, "label", "l");
            acta_node_rect(n, 0, 0, 40, 16);
            acta_node_text(n, "one");
            (void)acta_frame_end(r);
            t = acta_trace_last(r);
            LAW("L4.19 a restored session's first frame is a "
                "first-frame readout (the tables are derivations, "
                "not history — restore replays payloads) — the "
                "over-wide diff is the honest conservative answer",
                t->from == 0 && t->added == 2);
            acta_close(r);
        }
        acta_close(a);
    }

    /* ============ L4 (cont.): the damage region list (ADR-0110) ============ */
    {
        acta *a = acta_open("regions");
        const acta_trace *t;
        acta_node *root, *n;
        char payload_want[128];
        const char *pl;

        /* frame 1: two boxes at opposite corners */
        root = acta_frame_begin(a);
        n = acta_node_child(root, "box", "tl");
        acta_node_rect(n, 0, 0, 10, 10);
        n = acta_node_child(root, "box", "br");
        acta_node_rect(n, 100, 100, 10, 10);
        (void)acta_frame_end(a);

        /* frame 2: both boxes MOVE — two disjoint owed areas */
        root = acta_frame_begin(a);
        n = acta_node_child(root, "box", "tl");
        acta_node_rect(n, 0, 1, 10, 10);          /* moved down 1 */
        n = acta_node_child(root, "box", "br");
        acta_node_rect(n, 100, 101, 10, 10);      /* moved down 1 */
        (void)acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.20 two disjoint changes stay TWO regions (the "
            "channel re-renders two boxes, not one full-width "
            "bounding box); the union box is the list's fold (the "
            "list order is the sorted-row diff order: br before tl)",
            t->has_damage && t->nregions == 2 &&
            t->regions[0][0] == 100.0 && t->regions[0][1] == 100.0 &&
            t->regions[0][2] == 10.0 && t->regions[0][3] == 11.0 &&
            t->regions[1][0] == 0.0 && t->regions[1][1] == 0.0 &&
            t->regions[1][2] == 10.0 && t->regions[1][3] == 11.0 &&
            t->damage_x == 0.0 && t->damage_y == 0.0 &&
            t->damage_w == 110.0 && t->damage_h == 111.0);

        /* adjacent changes MERGE (touching regions paint cheaper
         * as one clip): tl moves again (it owes), a NEW box
         * touches tl's owed area — they become one region */
        root = acta_frame_begin(a);
        n = acta_node_child(root, "box", "tl");
        acta_node_rect(n, 0, 2, 10, 10);          /* moved: owes
                                                    * (0,1,10,11) */
        n = acta_node_child(root, "box", "br");
        acta_node_rect(n, 100, 100, 10, 10);      /* moved back */
        n = acta_node_child(root, "box", "adj");
        acta_node_rect(n, 10, 3, 5, 5);           /* new, TOUCHES
                                                    * tl's owed
                                                    * area at x=10 */
        (void)acta_frame_end(a);
        t = acta_trace_last(a);
        LAW("L4.21 regions that touch MERGE (the union of the two "
            "is one rectangle — adjacency is cheap to paint); "
            "disjoint regions stay separate",
            t->nregions == 2 &&
            t->regions[0][0] == 0.0 && t->regions[0][1] == 1.0 &&
            t->regions[0][2] == 15.0 && t->regions[0][3] == 11.0 &&
            t->regions[1][0] == 100.0);

        /* the cap: more disjoint changes than ACTA_DAMAGE_MAX
         * merge to the cap, closest pair first; the union box is
         * unaffected */
        {
            acta *c = acta_open("regions-cap");
            int k;
            root = acta_frame_begin(c);
            for (k = 0; k < ACTA_DAMAGE_MAX + 4; k++) {
                n = acta_node_child(root, "box", "b");
                if (!n) break;
                acta_node_rect(n, 0.0 + 40.0 * k, 0, 10, 10);
            }
            (void)acta_frame_end(c);
            root = acta_frame_begin(c);
            for (k = 0; k < ACTA_DAMAGE_MAX + 4; k++) {
                n = acta_node_child(root, "box", "b");
                if (!n) break;
                acta_node_rect(n, 0.0 + 40.0 * k, 1, 10, 10);
            }
            (void)acta_frame_end(c);
            t = acta_trace_last(c);
            LAW("L4.22 the region list is CAPPED at "
                "ACTA_DAMAGE_MAX (a damage list that grew with the "
                "tree would be a second tree): over the cap the "
                "closest pair merges, and the union box still "
                "covers everything owed",
                t->nregions == ACTA_DAMAGE_MAX &&
                t->damage_x == 0.0 &&
                t->damage_w >= 40.0 * (ACTA_DAMAGE_MAX + 3) + 10.0);
            acta_close(c);
        }

        /* the payload carries the regions (ledger-first-class like
         * the box) */
        pl = acta_at(a, (acta_seq)acta_len(a))->payload;
        (void)pl;
        /* find the last present.frame payload via the fold */
        {
            const acta_entry *fe = NULL;
            acta_seq fs;
            for (fs = 1; fs <= (acta_seq)acta_len(a); fs++) {
                const acta_entry *e = acta_at(a, fs);
                if (e && strcmp(e->kind, "present.frame") == 0)
                    fe = e;
            }
            pl = fe ? fe->payload : "";
        }
        snprintf(payload_want, sizeof(payload_want),
                 "\"regions\":[");
        LAW("L4.23 the regions ride the frame entry's payload "
            "beside the union box (ledger-first-class, replayable)",
            strstr(pl, payload_want) != NULL &&
            strstr(pl, "\"damage\"") != NULL);
        acta_close(a);
    }

    /* ============ L5 (cont.): the frugal walk (ADR-0110) ============ */
    {
        acta *a = acta_open("frugal");
        acta_raster *full, *part, *lod_full, *lod_sk, *lod_rd, *stale;
        acta_node *root, *far;
        int x, y, ok;

        /* a tree with a text-bearing box at the left and a
         * separate subtree at the right (ON the raster: the FULL
         * render owes it a visit; a left-half region does not) */
        root = acta_frame_begin(a);
        {
            acta_node *near_box = acta_node_child(root, "box", "near");
            acta_node_rect(near_box, 0, 0, 30, 20);
            acta_node_flag(near_box, "bg", "#2E5E4E");   /* ink for
                                                    * SKELETAL */
            acta_node_text(near_box, "HELLO");
        }
        far = acta_node_child(root, "panel", "far");
        {
            acta_node *f1 = acta_node_child(far, "box", "f1");
            acta_node_rect(far, 32, 0, 60, 60);
            acta_node_rect(f1, 34, 2, 28, 28);
            acta_node_flag(f1, "bg", "#8C3B2E");
        }
        (void)acta_frame_end(a);
        /* 4 nodes: root, near, far, f1 */

        full = acta_raster_new(64, 32);
        part = acta_raster_new(64, 32);
        acta_raster_render(a, full);
        LAW("L5.21 the full render walks every node (the culling "
            "law's baseline: nothing is culled when the clip is "
            "the whole canvas)",
            acta_raster_walked(full) == 4);

        acta_raster_render_region(a, part, 0, 0, 32, 32);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 32; x++)
                if (acta_raster_pixel(part, x, y) !=
                    acta_raster_pixel(full, x, y)) ok = 0;
        /* the left half misses the far subtree entirely (its
         * bounds start at x=32): far AND f1 are culled together —
         * walked counts root + near only */
        LAW("L5.22 a region that misses a subtree CULLS it whole "
            "(the subtree's nodes are not visited) and the region "
            "law still holds — the cull changes the WORK, never "
            "the pixels",
            acta_raster_walked(part) == 2 && ok);

        /* the LOD ladder, wired (ADR-0110) */
        lod_full = acta_raster_new(64, 32);
        acta_raster_render_lod(a, lod_full, 0, 0, 64, 32, ACTA_LOD_FULL);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 64; x++)
                if (acta_raster_pixel(lod_full, x, y) !=
                    acta_raster_pixel(full, x, y)) ok = 0;
        LAW("L5.23 render_lod at FULL is acta_raster_render's "
            "pixels (the ladder's top rung is the declared visuals, "
            "byte-identical)",
            ok && acta_raster_walked(lod_full) == 4);

        lod_sk = acta_raster_new(64, 32);
        acta_raster_render_lod(a, lod_sk, -1, -1, -1, -1,
                               ACTA_LOD_SKELETAL);
        {
            /* fg ink is BLACK on the colored fills; the metric is
             * the BLACK count (a non-white count cannot see glyphs
             * that recolor already-inked box pixels) */
            int black_full = 0, black_sk = 0, ink_sk = 0;
            for (y = 0; y < 32; y++)
                for (x = 0; x < 64; x++) {
                    if (acta_raster_pixel(full, x, y) == 0x000000u)
                        black_full++;
                    if (acta_raster_pixel(lod_sk, x, y) == 0x000000u)
                        black_sk++;
                    if (acta_raster_pixel(lod_sk, x, y) != 0x00FFFFFFu)
                        ink_sk++;
                }
            LAW("L5.24 SKELETAL paints the structure and NOT the "
                "text (the fills are there — ink on canvas — but "
                "not one glyph pixel: the channel's one degradation "
                "lever)",
                ink_sk > 0 && black_full > 0 && black_sk == 0);
        }

        lod_rd = acta_raster_new(64, 32);
        acta_raster_render_lod(a, lod_rd, -1, -1, -1, -1,
                               ACTA_LOD_REDUCED);
        {
            /* "HELLO" = 5 cells x 8 = 40 wide, 16 tall, at the
             * anchor (2,2), clipped to the node rect (30x20 at
             * origin): the bar is [2,2,30x16) — 30*16 px of fg,
             * the node bg fills 30x20 minus nothing... assert the
             * bar's inner area is fg and the pixel right of the
             * bar (past the clip) is the node bg */
            uint32_t fgpx = acta_raster_pixel(lod_rd, 10, 10);
            uint32_t past = acta_raster_pixel(lod_rd, 31, 10);
            LAW("L5.25 REDUCED paints one placeholder bar per text "
                "line (the line's cell extent as a solid rect — "
                "wireframe honesty: cheaper than glyphs, the same "
                "footprint)",
                fgpx == 0x000000u &&          /* the bar is fg ink */
                past != 0x000000u);           /* past the node's
                                                * clip: no bar */
        }

        stale = acta_raster_new(64, 32);
        for (y = 0; y < 32; y++)
            for (x = 0; x < 64; x++)
                ;                              /* the raster's ctor
                                                * already set the
                                                * white sentinel */
        acta_raster_render_lod(a, stale, -1, -1, -1, -1,
                               ACTA_LOD_STALE);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 64; x++)
                if (acta_raster_pixel(stale, x, y) != 0x00FFFFFFu)
                    ok = 0;
        LAW("L5.26 STALE paints NOTHING (the frame is dropped; the "
            "caller keeps the last raster — the budget ladder's "
            "own contract, now the channel's too)",
            ok && acta_raster_walked(stale) == 0);

        acta_raster_free(full);
        acta_raster_free(part);
        acta_raster_free(lod_full);
        acta_raster_free(lod_sk);
        acta_raster_free(lod_rd);
        acta_raster_free(stale);
        acta_close(a);
    }

    /* ============ L5 (cont.): the composite face (ADR-0111) ============ */
    {
        acta *a = acta_open("face");
        acta_raster *r;
        acta_node *root, *nb;
        int x, y;

        /* a plain ASCII cell as the reference: "e" at (2,2) */
        root = acta_frame_begin(a);
        nb = acta_node_child(root, "box", "b");
        acta_node_rect(nb, 0, 0, 200, 40);
        acta_node_text(nb, "e\xC3\xA9x");       /* e é x */
        (void)acta_frame_end(a);
        r = acta_raster_new(200, 40);
        acta_raster_render(a, r);

        /* the é's accent: rows 0-1 of the SECOND cell (x offset
         * 8..16) must carry ink the plain e does not (row 0 of the
         * FIRST cell is empty for a lowercase e) */
        {
            int accent_ink = 0;
            for (y = 0; y < 2; y++)
                for (x = 10; x < 16; x++)
                    if (acta_raster_pixel(r, x, y + 2) == 0x000000u)
                        accent_ink++;
            LAW("L5.27 a synthesized accented letter renders its "
                "base glyph PLUS the diacritic's ink (the accent "
                "rows carry pixels the plain base does not)",
                accent_ink > 0);
        }

        /* one codepoint = one cell: the x after é sits at cell 2
         * (x offset 16..24), not cell 3 — UTF-8 bytes do not
         * double-advance */
        {
            int x_ink = 0, ink_start = -1;
            for (x = 16; x < 26; x++)
                for (y = 2; y < 18; y++)
                    if (acta_raster_pixel(r, x, y) == 0x000000u) {
                        x_ink++;
                        if (ink_start < 0) ink_start = x;
                    }
            LAW("L5.28 UTF-8 text advances ONE cell per codepoint "
                "(a 2-byte char takes 8px, not 16px — the codepoint "
                "after é renders in the very next cell)",
                x_ink > 0 && ink_start >= 16 && ink_start < 24);
        }
        acta_raster_free(r);
        acta_close(a);

        /* the honest refusals: standalone letters and invalid
         * sequences draw nothing, advance one cell, stay
         * deterministic */
        {
            acta *b = acta_open("face2");
            acta_raster *r1, *r2;
            acta_node *root2, *nb2;
            const char *txt = "a\xC3\x9Fz";   /* a ß z: ß has no
                                            * ASCII composition */
            root2 = acta_frame_begin(b);
            nb2 = acta_node_child(root2, "box", "b");
            acta_node_rect(nb2, 0, 0, 200, 40);
            acta_node_text(nb2, txt);
            (void)acta_frame_end(b);
            r1 = acta_raster_new(200, 40);
            r2 = acta_raster_new(200, 40);
            acta_raster_render(b, r1);
            acta_raster_render(b, r2);
            {
                /* the ß's cell (8..16): only ink allowed is none
                 * (the standalone letter draws nothing); a and z
                 * render around it */
                int mid_ink = 0, side_ink = 0;
                for (y = 0; y < 20; y++) {
                    for (x = 10; x < 18; x++)   /* cell 1: the
                                        * standalone letter (the
                                        * anchor is +2, so cell k
                                        * spans 2+8k..10+8k) */
                        if (acta_raster_pixel(r1, x, y) == 0x000000u)
                            mid_ink++;
                    for (x = 2; x < 10; x++)    /* cell 0: the a */
                        if (acta_raster_pixel(r1, x, y) == 0x000000u)
                            side_ink++;
                }
                LAW("L5.29 the standalone letters (\xC3\x9F) draw "
                    "nothing but advance one cell (the z renders "
                    "in cell 2 — the neighbors' positions prove "
                    "the cursor moved exactly one)",
                    mid_ink == 0 && side_ink > 0);
            }
            {
                int same = 1;
                for (y = 0; y < 40; y++)
                    for (x = 0; x < 200; x++)
                        if (acta_raster_pixel(r1, x, y) !=
                            acta_raster_pixel(r2, x, y)) same = 0;
                LAW("L5.30 the composite render is deterministic "
                    "(two renders, identical pixels — the synthesis "
                    "and the decoder are pure functions of the "
                    "bytes)",
                    same);
            }
            acta_raster_free(r1);
            acta_raster_free(r2);
            acta_close(b);
        }

        /* invalid UTF-8: a lone continuation byte and a truncated
         * 2-byte sequence — no ink, one cell, no stall */
        {
            acta *c = acta_open("face3");
            acta_raster *r;
            acta_node *root3, *nb3;
            root3 = acta_frame_begin(c);
            nb3 = acta_node_child(root3, "box", "b");
            acta_node_rect(nb3, 0, 0, 200, 40);
            acta_node_text(nb3, "a\x80\xC3z");  /* lone cont, cut */
            (void)acta_frame_end(c);
            r = acta_raster_new(200, 40);
            acta_raster_render(c, r);
            {
                /* cells 1 (\x80) and 2 (\xC3) draw nothing; the
                 * z renders at cell 3 (offset 24..32) */
                int bad_ink = 0, z_ink = 0;
                for (y = 0; y < 20; y++) {
                    for (x = 10; x < 26; x++)   /* cells 1-2: the
                                        * lone continuation byte and
                                        * the truncated 2-byte head */
                        if (acta_raster_pixel(r, x, y) == 0x000000u)
                            bad_ink++;
                    for (x = 26; x < 34; x++)   /* cell 3: the z */
                        if (acta_raster_pixel(r, x, y) == 0x000000u)
                            z_ink++;
                }
                LAW("L5.31 invalid UTF-8 degrades honestly: no ink "
                    "for the bad sequences, one cell each, and the "
                    "next codepoint renders where the cursor said "
                    "(never a stall, never a double-advance)",
                    bad_ink == 0 && z_ink > 0);
            }
            acta_raster_free(r);
            acta_close(c);
        }
    }

    /* ============ L5 (cont.): the region render (ADR-0106) ============ */
    {
        acta *a = acta_open("region");
        acta_raster *full, *reg, *dmg, *full2, *empty;
        acta_node *root, *n1, *n2;
        const acta_trace *t;
        int x, y, ok;

        /* frame 1: a themed canvas, an inked box, a second box */
        root = acta_frame_begin(a);
        acta_node_flag(root, "bg", "#F4F1EA");
        n1 = acta_node_child(root, "box", "a");
        acta_node_rect(n1, 2, 2, 20, 14);
        acta_node_flag(n1, "bg", "#2E5E4E");
        acta_node_text(n1, "OK");
        n2 = acta_node_child(root, "box", "b");
        acta_node_rect(n2, 30, 10, 12, 12);
        acta_node_flag(n2, "bg", "#8C3B2E");
        acta_frame_end(a);

        full = acta_raster_new(48, 32);
        dmg = acta_raster_new(48, 32);
        reg = acta_raster_new(48, 32);
        empty = acta_raster_new(48, 32);
        acta_raster_render(a, full);
        acta_raster_render(a, dmg);        /* frame-1 pixels, twice */

        /* the region law, against a fresh raster */
        acta_raster_render_region(a, reg, 10, 6, 20, 14);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 48; x++) {
                int inside = x >= 10 && x < 30 && y >= 6 && y < 20;
                if (inside) {
                    if (acta_raster_pixel(full, x, y) !=
                        acta_raster_pixel(reg, x, y)) ok = 0;
                } else if (acta_raster_pixel(reg, x, y) !=
                           0x00FFFFFFu) {
                    ok = 0;    /* outside: the fresh raster's white
                                * default survives untouched */
                }
            }
        /* an empty region repaints nothing */
        acta_raster_render_region(a, empty, 10, 10, 0, 5);
        for (y = 0; y < 32 && ok; y++)
            for (x = 0; x < 48; x++)
                if (acta_raster_pixel(empty, x, y) != 0x00FFFFFFu) {
                    ok = 0;
                    break;
                }
        LAW("L5.19 the region law: inside the region, pixels "
            "identical to a full render; outside, untouched — and "
            "an empty region repaints nothing",
            ok);

        /* frame 2: box b moves to overlap box a — the damage box
         * drives an incremental re-render of the OLD raster */
        root = acta_frame_begin(a);
        acta_node_flag(root, "bg", "#F4F1EA");
        n1 = acta_node_child(root, "box", "a");
        acta_node_rect(n1, 2, 2, 20, 14);
        acta_node_flag(n1, "bg", "#2E5E4E");
        acta_node_text(n1, "OK");
        n2 = acta_node_child(root, "box", "b");
        acta_node_rect(n2, 25, 8, 12, 12);
        acta_node_flag(n2, "bg", "#8C3B2E");
        acta_frame_end(a);
        t = acta_trace_last(a);
        full2 = acta_raster_new(48, 32);
        acta_raster_render(a, full2);
        LAW("L5.20a the move's damage covers both areas",
            t->has_damage && t->changed == 1 &&
            t->damage_x == 25.0 && t->damage_y == 8.0 &&
            t->damage_w == 17.0 && t->damage_h == 14.0);
        acta_raster_render_region(a, dmg,
                                  (int)t->damage_x, (int)t->damage_y,
                                  (int)t->damage_w, (int)t->damage_h);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 48; x++) {
                int inside = x >= 25 && x < 42 && y >= 8 && y < 22;
                if (inside) {
                    if (acta_raster_pixel(dmg, x, y) !=
                        acta_raster_pixel(full2, x, y)) ok = 0;
                } else if (acta_raster_pixel(dmg, x, y) !=
                           acta_raster_pixel(full, x, y)) {
                    ok = 0;    /* outside: the OLD pixels survive */
                }
            }
        LAW("L5.20 the damage box is the natural region: re-render "
            "exactly it and the raster matches the new frame inside, "
            "the old frame outside (the window consumer's pattern)",
            ok);

        acta_raster_free(full);
        acta_raster_free(full2);
        acta_raster_free(dmg);
        acta_raster_free(reg);
        acta_raster_free(empty);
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

    /* ============ the world session (ADR-0114): K1-K4 ============
     *
     * The third-edition face on the ledger: the world is a fold of
     * world.* entries (K1), an act is an optimistic transaction
     * (K2), derived values settle by tracked dependency at most
     * once and present happens after settle (K3), and affordances
     * are a function of the world's state (K4). One law per claim,
     * the battery's own discipline.
     * ================================================== */

    /* the fixtures live at file scope (C has no nested fns) */

    /* ================= K1: the world of objects =============== */
    {
            acta *a = acta_open("k1");
            acta_obj_id r1, r2, r3;
            const char *d0, *d1;
            acta_obj_id ids[8];
            size_t n;

            acta_vocab_define(a, &rect_def);

            r1 = acta_world_create(a, "rect", "{\"x\":1,\"y\":1}", ACTA_HUMAN);
            r2 = acta_world_create(a, "rect", "{\"x\":5,\"y\":1}", ACTA_HUMAN);
            r3 = acta_world_create(a, "rect", "{\"x\":9,\"y\":3}", ACTA_HUMAN);
            LAW("K1.1 create goes through the single gate and mints dense ids",
                r1 == 1 && r2 == 2 && r3 == 3 &&
                acta_len(a) == 3);
            d0 = acta_dump(a);
            LAW("K1.2 the dump carries the world entries",
                strstr(d0, "world.create") != NULL &&
                strstr(d0, "\"id\":2") != NULL);

            LAW("K1.3 the world is a fold: undo un-creates, redo restores",
                acta_undo(a) != 0 && !acta_world_has(a, 3) &&
                acta_world_has(a, 2) &&
                acta_redo(a) != 0 && acta_world_has(a, 3));

            (void)acta_world_act(a, 2, "move", "{\"x\":7,\"y\":1}", ACTA_HUMAN);
            LAW("K1.4 fields are the last visible act's fields",
                acta_world_has(a, 2) &&
                strcmp(acta_world_fields(a, 2), "{\"x\":7,\"y\":1}") == 0);

            LAW("K1.5 the stamp is the last world entry's seq",
                acta_world_stamp(a, 2) == 4);

            (void)acta_world_erase(a, 1, ACTA_HUMAN);
            LAW("K1.6 erase removes the object; acting on it refuses",
                !acta_world_has(a, 1) &&
                acta_world_act(a, 1, "move", "{\"x\":2}", ACTA_HUMAN) == 0 &&
                acta_len(a) == 5);
            n = acta_world_each(a, ids, 8);
            LAW("K1.7 each enumerates the present ids ascending",
                n == 2 && ids[0] == 2 && ids[1] == 3);

            LAW("K1.8 an undefined type is refused at create",
                acta_world_create(a, "circle", "{}", ACTA_HUMAN) == 0 &&
                acta_len(a) == 5);
            (void)d1;
            acta_close(a);
    }

    {
            /* K1.9: the world survives its own compaction — the
             * epoch's in-memory snapshot answers the fold */
            acta *a = acta_open("k1c");
            acta_obj_id r;
            char before[64];
            size_t i;

            acta_vocab_define(a, &rect_def);
            for (i = 0; i < 6; i++)
                (void)acta_world_create(a, "rect", "{\"x\":1}", ACTA_HUMAN);
            r = acta_world_create(a, "rect", "{\"x\":42}", ACTA_HUMAN);
            snprintf(before, sizeof(before), "%s", acta_world_fields(a, r));
            LAW("K1.9a the world folds through compaction byte-identical",
                acta_compact(a, 2, NULL, NULL) > 0 &&
                acta_world_fields(a, r) != NULL &&
                strcmp(acta_world_fields(a, r), before) == 0 &&
                acta_world_has(a, 1) && !acta_world_has(a, 0));
            LAW("K1.9b the mint survives compaction (never reused)",
                acta_world_create(a, "rect", "{\"x\":2}", ACTA_HUMAN) == r + 1);
            acta_close(a);
    }

    /* ================= K2: the turn ============================ */
    {
            acta *a = acta_open("k2");
            acta_turn *t;
            acta_obj_id r1, r2;
            const char *d_before;

            acta_vocab_define(a, &rect_def);
            r1 = acta_world_create(a, "rect", "{\"x\":1,\"y\":1}", ACTA_HUMAN);
            r2 = acta_world_create(a, "rect", "{\"x\":5,\"y\":1}", ACTA_HUMAN);
            d_before = dup_cstr(acta_dump(a));

            t = acta_turn_open(a, ACTA_HUMAN);
            LAW("K2.10 one turn in flight: a second open refuses",
                t != NULL && acta_turn_open(a, ACTA_HUMAN) == NULL);
            (void)acta_turn_read(t, r1);
            (void)acta_turn_act(t, r1, "move", "{\"x\":3,\"y\":1}");
            LAW("K2.1 buffered acts are invisible to the ledger",
                strcmp(acta_dump(a), d_before) == 0);
            LAW("K2.2 the turn sees the provisional world; the present does not",
                strcmp(acta_turn_get(t, r1), "{\"x\":3,\"y\":1}") == 0 &&
                strcmp(acta_world_fields(a, r1), "{\"x\":1,\"y\":1}") == 0);
            acta_turn_abort(t);
            LAW("K2.3 abort: nothing happened (dump identical)",
                strcmp(acta_dump(a), d_before) == 0);
            LAW("K2.12 the aborted turn's minted ids are never reused",
                acta_world_create(a, "rect", "{\"x\":2}", ACTA_HUMAN) == r2 + 1);
            free((char *)d_before);

            t = acta_turn_open(a, ACTA_HUMAN);
            (void)acta_turn_read(t, r1);
            (void)acta_turn_act(t, r1, "move", "{\"x\":4,\"y\":1}");
            LAW("K2.4 commit appends the buffered acts through the gate",
                acta_turn_commit(t) == 1 &&
                strcmp(acta_world_fields(a, r1), "{\"x\":4,\"y\":1}") == 0 &&
                acta_len(a) == 4);
            LAW("K2.14 a committed turn cannot commit again",
                acta_turn_commit(t) == -1);

            /* the stale case: read, another actor acts, commit */
            t = acta_turn_open(a, ACTA_HUMAN);
            (void)acta_turn_read(t, r2);
            (void)acta_world_act(a, r2, "move", "{\"x\":9,\"y\":1}", ACTA_MACHINE);
            {
                acta_obj_id conf[4];
                int bok = acta_turn_act(t, r2, "move", "{\"x\":6,\"y\":1}");
                int brc = acta_turn_commit(t);
                size_t nconf = acta_turn_conflicts(t, conf, 4);
                LAW("K2.5 a stale read refuses: conflicts listed, nothing applied",
                    bok == 1 && brc == 0 &&
                    nconf == 1 && conf[0] == r2 &&
                    strcmp(acta_world_fields(a, r2), "{\"x\":9,\"y\":1}") == 0);
                LAW("K2.9 the actor's override commits despite the conflict",
                    acta_turn_force(t) == 1 &&
                    strcmp(acta_world_fields(a, r2), "{\"x\":6,\"y\":1}") == 0);
            }

            /* the boundary: an object last touched exactly at the
             * base world is NOT a conflict (mutant M10's killer) */
            {
                acta_obj_id r3;
                acta *b = acta_open("k2b");
                acta_turn *u;
                acta_vocab_define(b, &rect_def);
                r3 = acta_world_create(b, "rect", "{\"x\":1}", ACTA_HUMAN);
                u = acta_turn_open(b, ACTA_HUMAN);
                (void)acta_turn_read(u, r3);
                (void)acta_turn_act(u, r3, "move", "{\"x\":2}");
                LAW("K2.6 a read at the base is not a conflict",
                    acta_turn_commit(u) == 1);
                acta_close(b);
            }

            /* unread objects changing does not refuse the turn */
            {
                acta *b = acta_open("k2c");
                acta_obj_id ra, rb;
                acta_turn *u;
                acta_vocab_define(b, &rect_def);
                ra = acta_world_create(b, "rect", "{\"x\":1}", ACTA_HUMAN);
                rb = acta_world_create(b, "rect", "{\"x\":2}", ACTA_HUMAN);
                u = acta_turn_open(b, ACTA_HUMAN);
                (void)acta_turn_read(u, ra);
                (void)acta_world_act(b, rb, "move", "{\"x\":8}", ACTA_MACHINE);
                (void)acta_turn_act(u, ra, "move", "{\"x\":4}");
                LAW("K2.7 an unread object changing is not the turn's conflict",
                    acta_turn_commit(u) == 1);
                acta_close(b);
            }

            /* undo below the base between read and commit refuses */
            {
                acta *b = acta_open("k2d");
                acta_obj_id rb;
                acta_turn *u;
                acta_vocab_define(b, &rect_def);
                (void)acta_world_create(b, "rect", "{\"x\":1}", ACTA_HUMAN);
                rb = acta_world_create(b, "rect", "{\"x\":2}", ACTA_HUMAN);
                u = acta_turn_open(b, ACTA_HUMAN);
                (void)acta_turn_read(u, rb);
                (void)acta_turn_act(u, rb, "move", "{\"x\":5}");
                acta_undo(b);               /* the base world includes
                                              * rb's create; the visible
                                              * present no longer does */
                LAW("K2.8 an undo crossing the base refuses the turn",
                    acta_turn_commit(u) == 0);
                acta_close(b);
            }

            /* the empty turn and the created exemption */
            {
                acta *b = acta_open("k2e");
                acta_turn *u;
                acta_obj_id fresh;
                acta_vocab_define(b, &rect_def);
                u = acta_turn_open(b, ACTA_HUMAN);
                LAW("K2.11 an empty turn is not an act",
                    acta_turn_commit(u) == -1);
                fresh = acta_turn_create(u, "rect", "{\"x\":9}");
                (void)acta_turn_read(u, fresh);
                (void)acta_turn_act(u, fresh, "move", "{\"x\":10}");
                LAW("K2.13 a created object is exempt from validation; "
                    "acting on it in the same turn works",
                    fresh > 0 &&
                    acta_turn_commit(u) == 1 &&
                    strcmp(acta_world_fields(b, fresh), "{\"x\":10}") == 0);
                acta_close(b);
            }

            /* the vocabulary gates the turn's buffered acts */
            {
                acta *b = acta_open("k2f");
                acta_obj_id ra;
                acta_turn *u;
                acta_vocab_define(b, &rect_def);
                ra = acta_world_create(b, "rect", "{\"x\":1}", ACTA_HUMAN);
                (void)acta_world_act(b, ra, "lock",
                                      "{\"x\":1,\"locked\":true}", ACTA_HUMAN);
                u = acta_turn_open(b, ACTA_HUMAN);
                LAW("K2.15 an unafforded verb is refused at buffer time",
                    acta_turn_act(u, ra, "move", "{\"x\":2}") == 0 &&
                    acta_turn_act(u, ra, "unlock",
                                  "{\"x\":1,\"locked\":false}") == 1);
                acta_turn_abort(u);
                acta_close(b);
            }
            acta_close(a);
    }

    /* ================= K3: derived settlement ================== */
    {
            acta *a = acta_open("k3");
            acta_obj_id ra, rb;
            dctx da = {0, 0, NULL}, db = {0, 0, NULL}, dc = {0, 0, NULL};
            dctx chain = {0, 0, NULL};
            acta_derive *va, *vb, *vcnt;

            acta_vocab_define(a, &rect_def);
            ra = acta_world_create(a, "rect", "{\"x\":1}", ACTA_HUMAN);
            rb = acta_world_create(a, "rect", "{\"x\":5}", ACTA_HUMAN);
            da.id = ra; db.id = rb; dc.id = 0;
            va = acta_derive_new(a, "xa", d_obj, &da);
            vb = acta_derive_new(a, "xb", d_obj, &db);
            LAW("K3.1 at-most-once: a clean world settles nothing",
                acta_settle(a) == 2 &&
                acta_derive_value(a, "xa") == 1.0 &&
                acta_derive_value(a, "xb") == 5.0 &&
                acta_settle(a) == 0 && da.evals == 1 && db.evals == 1);

            (void)acta_world_act(a, ra, "move", "{\"x\":3}", ACTA_HUMAN);
            LAW("K3.2 only the dependents of the changed object recompute",
                acta_settle(a) == 1 && da.evals == 2 && db.evals == 1 &&
                acta_derive_value(a, "xa") == 3.0);

            /* early cutoff: an act that leaves the value unchanged */
            (void)acta_world_act(a, ra, "move", "{\"x\":3}", ACTA_HUMAN);
            LAW("K3.3 an unchanged value does not propagate",
                acta_settle(a) == 1 && da.evals == 3 && db.evals == 1);

            /* the value moves again (mutant M9's killer) */
            (void)acta_world_act(a, ra, "move", "{\"x\":8}", ACTA_HUMAN);
            LAW("K3.4 a changed value moves the stamp (downstream owes)",
                acta_settle(a) == 1 && da.evals == 4 &&
                acta_derive_value(a, "xa") == 8.0);

            /* a chain: c reads b reads a */
            va = va; vb = vb;
            chain.of = "xa";
            (void)acta_derive_new(a, "double", d_derived, &chain);
            LAW("K3.5 a chain settles in order, each at most once",
                acta_settle(a) == 1 &&
                acta_derive_value(a, "double") == 16.0 &&
                chain.evals == 1);

            /* membership: creating an object dirties the enumerator */
            vcnt = acta_derive_new(a, "count", d_count, &dc);
            LAW("K3.6 enumerating depends on membership",
                acta_settle(a) == 1 && acta_derive_value(a, "count") == 2 &&
                dc.evals == 1);
            (void)acta_world_create(a, "rect", "{\"x\":2}", ACTA_HUMAN);
            LAW("K3.7 a create re-dirties the enumerator",
                acta_settle(a) == 1 && acta_derive_value(a, "count") == 3);
            (void)vcnt;

            /* the cycle is refused */
            (void)acta_derive_new(a, "cyc-a", d_cyc_a, NULL);
            (void)acta_derive_new(a, "cyc-b", d_cyc_b, NULL);
            (void)acta_settle(a);
            /* the node where the cycle was DETECTED carries the error
             * flag; every member of the cycle reads NaN (the refusal
             * propagates as a value, the flag marks the cycle) */
            LAW("K3.8 a dependency cycle is refused, loudly",
                (acta_derive_error(a, "cyc-a") ||
                 acta_derive_error(a, "cyc-b")) &&
                acta_derive_value(a, "cyc-a") != acta_derive_value(a, "cyc-a") &&
                acta_derive_value(a, "cyc-b") != acta_derive_value(a, "cyc-b"));

            /* undo rolls the derived value with the world */
            acta_undo(a);              /* undo the create */
            LAW("K3.9 undo rolls the derived value back",
                acta_settle(a) == 2 &&
                acta_derive_value(a, "count") == 2 && dc.evals == 3);
            acta_close(a);
    }

    {
            /* the frame settles first (present after settle) */
            acta *a = acta_open("k3f");
            acta_obj_id ra;
            dctx da = {0, 0, NULL};
            acta_node *root, *label;

            acta_vocab_define(a, &rect_def);
            ra = acta_world_create(a, "rect", "{\"x\":1}", ACTA_HUMAN);
            da.id = ra;
            (void)acta_derive_new(a, "xa", d_obj, &da);
            root = acta_frame_begin(a);
            label = acta_node_child(root, "label", "x");
            acta_node_text(label, "unset");
            (void)acta_frame_end(a);
            LAW("K3.10 frame_end settles before presenting",
                acta_derive_dirty(a, "xa") == false);
            (void)acta_world_act(a, ra, "move", "{\"x\":7}", ACTA_HUMAN);
            root = acta_frame_begin(a);
            label = acta_node_child(root, "label", "x");
            acta_node_text(label, "set");
            (void)acta_frame_end(a);
            LAW("K3.11 the frame's derive is settled by construction",
                acta_derive_dirty(a, "xa") == false &&
                acta_derive_value(a, "xa") == 7.0);
            acta_close(a);
    }

    {
            /* the turn in flight moves the derived value; abort
             * restores it */
            acta *a = acta_open("k3t");
            acta_obj_id ra;
            dctx da = {0, 0, NULL};
            acta_turn *t;

            acta_vocab_define(a, &rect_def);
            ra = acta_world_create(a, "rect", "{\"x\":1}", ACTA_HUMAN);
            da.id = ra;
            (void)acta_derive_new(a, "xa", d_obj, &da);
            acta_settle(a);
            t = acta_turn_open(a, ACTA_HUMAN);
            (void)acta_turn_read(t, ra);
            (void)acta_turn_act(t, ra, "move", "{\"x\":6}");
            LAW("K3.12 settlement sees the turn's provisional world",
                acta_settle(a) == 1 &&
                acta_derive_value(a, "xa") == 6.0);
            acta_turn_abort(t);
            LAW("K3.13 abort restores the derived value",
                acta_settle(a) == 1 &&
                acta_derive_value(a, "xa") == 1.0 && da.evals == 3);
            acta_close(a);
    }

    /* ================= K4: the vocabulary ==================== */
    {
            acta *a = acta_open("k4");
            acta_obj_id ra;
            const char *verbs[8];
            size_t n;

            acta_vocab_define(a, &rect_def);
            ra = acta_world_create(a, "rect", "{\"x\":1}", ACTA_HUMAN);
            n = acta_affordances(a, ra, verbs, 8);
            LAW("K4.1 the affordance list is the declared, currently-true verbs",
                n == 2 && strcmp(verbs[0], "move") == 0 &&
                strcmp(verbs[1], "lock") == 0);

            LAW("K4.2 an afforded verb commits",
                acta_world_act(a, ra, "lock",
                               "{\"x\":1,\"locked\":true}", ACTA_HUMAN) != 0);
            n = acta_affordances(a, ra, verbs, 8);
            LAW("K4.3 affordances are a function of the state",
                n == 1 && strcmp(verbs[0], "unlock") == 0);

            LAW("K4.4 an unafforded verb refuses (nothing written)",
                acta_world_act(a, ra, "move", "{\"x\":2}", ACTA_HUMAN) == 0 &&
                acta_world_act(a, ra, "nudge", "{\"x\":2}", ACTA_HUMAN) == 0 &&
                strcmp(acta_world_fields(a, ra), "{\"x\":1,\"locked\":true}") == 0);

            acta_undo(a);
            n = acta_affordances(a, ra, verbs, 8);
            LAW("K4.5 undo rolls the affordances back with the world",
                n == 2 && strcmp(verbs[0], "move") == 0);

            (void)acta_world_erase(a, ra, ACTA_HUMAN);
            LAW("K4.6 an absent object affords nothing",
                acta_affordances(a, ra, verbs, 8) == 0);
            acta_close(a);
    }
    printf("\n%d/%d laws verified\n", g_pass, g_pass + g_fail);
    if (g_fail == 0) printf("ALL LAWS VERIFIED\n");
    return g_fail == 0 ? 0 : 1;
}
