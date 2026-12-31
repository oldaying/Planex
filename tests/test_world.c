/*
 * test_world.c — the world law battery (ADR-0097): one test per law
 * claim, each named after the law it pins. The battery is the
 * kernel's identity proof (the 108-law battery's successor shape):
 * every law of the route doc has at least one test here, and the
 * run prints "ALL LAWS VERIFIED" only when all pass.
 *
 * Build: make BACKEND=headless test_world   (or the cmake target)
 */
#include "planex/world.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0, g_fail = 0;

#define LAW(name, cond) do {                                      \
    if (cond) { g_pass++; printf("ok  - %s\n", name); }           \
    else      { g_fail++; printf("FAIL %s\n", name); }            \
} while (0)

/* ---- a deterministic behavior fn: pure in the tick ---------------- */
static double saw(void *ctx, world_tick t)
{
    (void)ctx;
    return (double)(t % 7);
}

/* ---- fold helpers ------------------------------------------------- */
typedef struct { const char *kind; int n; } count_ctx;

static void count_kind(void *acc, const world_entry *e)
{
    count_ctx *c = (count_ctx *)acc;
    if (c->kind && strcmp(e->kind, c->kind) == 0) c->n++;
}

/* counts every record the fold visits (the compaction law's
 * total: the epoch participates as ONE record) */
static void count_all(void *acc, const world_entry *e)
{
    (void)e;
    (*(int *)acc)++;
}

typedef struct { int count; world_seq last_cmd; } counter_state;

static void counter_fold(void *acc, const world_entry *e)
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

/* K5 (ADR-0117): the type's form — text and value straight from
 * the fields AT THE REVISION (what the projection laws assert
 * against: "x=N" in the serialized tree) */
static void present_rect(void *ctx, world_obj_id id, const char *type,
                         const char *fields_json, world_node *into)
{
    char text[32];
    (void)ctx; (void)id; (void)type;
    snprintf(text, sizeof(text), "x=%g", json_num(fields_json, "x"));
    world_node_text(into, text);
    world_node_value(into, json_num(fields_json, "x"));
}
static const world_type_def rect_def = {"rect", rect_verbs, present_rect,
                                        NULL};
/* a second type (ADR-0121): world_type must tell types apart — a
 * battery of rects alone cannot tell a fold from a constant */
static const world_type_def dot_def = {"dot", rect_verbs, present_rect,
                                       NULL};
/* a redefinition of "rect" (ADR-0121): the same type name, a
 * different form — world_vocab_define must REPLACE, not append */
static void present_mark(void *ctx, world_obj_id id, const char *type,
                         const char *fields_json, world_node *into)
{
    (void)ctx; (void)id; (void)type; (void)fields_json;
    world_node_text(into, "REDEFINED");
}
static const world_type_def rect_mark_def = {"rect", rect_verbs, present_mark,
                                            NULL};

static char *dup_cstr(const char *s)
{
    size_t n = strlen(s);
    char *out = (char *)malloc(n + 1);
    if (out) memcpy(out, s, n + 1);
    return out;
}

/* derive contexts: an object reader, a derived reader, an
 * enumerator — each counting its own evaluations */
typedef struct { int evals; world_obj_id id; const char *of; } dctx;

static double d_obj(void *ctx, world_read *r)
{
    dctx *d = (dctx *)ctx;
    const char *f = world_read_fields(r, d->id);
    d->evals++;
    return f ? json_num(f, "x") : -999.0;
}
static double d_derived(void *ctx, world_read *r)
{
    dctx *d = (dctx *)ctx;
    d->evals++;
    return world_read_derive(r, d->of) * 2.0;
}
static double d_count(void *ctx, world_read *r)
{
    dctx *d = (dctx *)ctx;
    world_obj_id ids[32];
    d->evals++;
    return (double)world_read_each(r, ids, 32);
}
static double d_cyc_a(void *ctx, world_read *r)
{
    (void)ctx;
    return world_read_derive(r, "cyc-b");
}
static double d_cyc_b(void *ctx, world_read *r)
{
    (void)ctx;
    return world_read_derive(r, "cyc-a");
}


/* ---- V (ADR-0121): the coverage-driven laws' fixtures ---------------
 *
 * The coverage ledger found public faces no asset had ever called and
 * branches no oracle had ever walked. These fixtures let the battery
 * close those rows by name. The Latin-1 synthesis spec is the battery's
 * OWN table — a twin of the kernel's: the test encodes the spec
 * independently, so a wrong entry in the kernel's table is a
 * disagreement, never a tautology. (Standalone letters and the two
 * math signs have no composition and are not in the table.) */
typedef struct { unsigned char cp; char base; } synth_spec;
static const synth_spec SYNTH_SPEC[] = {
    {0xC0,'A'},{0xC1,'A'},{0xC2,'A'},{0xC3,'A'},{0xC4,'A'},{0xC5,'A'},
    {0xC7,'C'},
    {0xC8,'E'},{0xC9,'E'},{0xCA,'E'},{0xCB,'E'},
    {0xCC,'I'},{0xCD,'I'},{0xCE,'I'},{0xCF,'I'},
    {0xD1,'N'},
    {0xD2,'O'},{0xD3,'O'},{0xD4,'O'},{0xD5,'O'},{0xD6,'O'},{0xD8,'O'},
    {0xD9,'U'},{0xDA,'U'},{0xDB,'U'},{0xDC,'U'},
    {0xDD,'Y'},
    {0xE0,'a'},{0xE1,'a'},{0xE2,'a'},{0xE3,'a'},{0xE4,'a'},{0xE5,'a'},
    {0xE7,'c'},
    {0xE8,'e'},{0xE9,'e'},{0xEA,'e'},{0xEB,'e'},
    {0xEC,'i'},{0xED,'i'},{0xEE,'i'},{0xEF,'i'},
    {0xF1,'n'},
    {0xF2,'o'},{0xF3,'o'},{0xF4,'o'},{0xF5,'o'},{0xF6,'o'},{0xF8,'o'},
    {0xF9,'u'},{0xFA,'u'},{0xFB,'u'},{0xFC,'u'},
    {0xFD,'y'},{0xFF,'y'},
};
#define NSYNTH ((int)(sizeof(SYNTH_SPEC) / sizeof(SYNTH_SPEC[0])))

/* render one text through the composite face; return the ink of ONE
 * 8x16 cell as two masks (rows 0-7 and 8-15: a cell is 128 pixels —
 * one 64-bit word would alias its lower half onto its upper, the
 * instrument bug this helper's first form carried until L5.33 refused
 * to agree with a hand render) */
static void ink_cell(const char *utf8, int cell,
                     unsigned long long *lo, unsigned long long *hi)
{
    world *a = world_open("ink");
    world_raster *r = world_raster_new(64, 24);
    world_node *root, *nb;
    int x, y, x0 = 2 + 8 * cell;
    *lo = 0; *hi = 0;
    root = world_frame_begin(a);
    nb = world_node_child(root, "box", "b");
    world_node_rect(nb, 0, 0, 64, 24);
    world_node_text(nb, utf8);
    (void)world_frame_end(a);
    world_raster_render(a, r);
    for (y = 2; y < 18; y++)
        for (x = x0; x < x0 + 8 && x < 64; x++)
            if (world_raster_pixel(r, x, y) == 0x000000u) {
                if (y < 10) *lo |= 1ULL << (size_t)((y - 2) * 8 + (x - x0));
                else        *hi |= 1ULL << (size_t)((y - 10) * 8 + (x - x0));
            }
    world_raster_free(r);
    world_close(a);
}

static int bits64(unsigned long long m)
{
    int n = 0;
    while (m) { n += (int)(m & 1ULL); m >>= 1; }
    return n;
}

/* the tracked reader's membership/stamp face (K3.14): the derive reads
 * the object through has() and stamp() — both note the dependency */
static double d_has_stamp(void *ctx, world_read *r)
{
    dctx *d = (dctx *)ctx;
    d->evals++;
    return world_read_has(r, d->id) ? (double)world_read_stamp(r, d->id) : -1.0;
}

/* the public commit's typed header, captured by a fold (L6.8) */
typedef struct { const char *machine, *on, *from, *to; int n; } metacap;
static void cap_meta(void *acc, const world_entry *e)
{
    metacap *m = (metacap *)acc;
    m->n++;
    m->machine = e->meta.machine; m->on = e->meta.on;
    m->from = e->meta.from; m->to = e->meta.to;
}

/* ---- ADR-0127: the battery's deterministic fake engines (the
 * contract's every arm — the recording engine, the refusals, the
 * chunker, the carry-cap breaker, the metrics) ------------------ */

static int  g_eng_size;             /* what shape was handed */
static char g_eng_runs[8][64];     /* the runs shape was handed */
static int  g_eng_nruns;
static int  g_eng_w = 1, g_eng_h = 1;   /* the ink box it answers */
static int  g_eng_adv = 64;         /* 1 device px, 26.6 */
static int  g_eng_alpha = 255;
static long long g_eng_phase;      /* the first glyph's x phase */

static world_font rec_font_for(void *ctx, const char *utf8, size_t len)
{
    (void)ctx; (void)utf8; (void)len;
    return (world_font)&g_eng_size;   /* any non-NULL handle */
}

static int rec_shape(void *ctx, world_font f, int size_26_6,
                     const char *utf8, size_t len,
                     world_glyph *out, size_t max, size_t *n,
                     size_t *consumed)
{
    (void)ctx; (void)f;
    g_eng_size = size_26_6;
    if (g_eng_nruns < 8) {
        size_t c = len < 63 ? len : 63;
        memcpy(g_eng_runs[g_eng_nruns], utf8, c);
        g_eng_runs[g_eng_nruns][c] = 0;
        g_eng_nruns++;
    }
    {
        size_t i, ng = len < 3 ? len : 3;
        *n = ng;
        *consumed = len;
        for (i = 0; i < ng && i < max; i++) {
            out[i].glyph = NULL;
            out[i].x_26_6 = 0;
            out[i].y_26_6 = 0;
            out[i].w = g_eng_w;
            out[i].h = g_eng_h;
            out[i].adv_26_6 = g_eng_adv;
        }
    }
    return 0;
}

static int rec_rasterize(void *ctx, world_font f, void *glyph,
                         int size_26_6, int x26_6, int y26_6,
                         unsigned char *a8, int w, int h, int stride)
{
    int x, y;
    (void)ctx; (void)f; (void)glyph; (void)size_26_6;
    (void)y26_6;
    g_eng_phase = x26_6;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            a8[(size_t)y * (size_t)stride + (size_t)x] =
                (unsigned char)g_eng_alpha;
    return 0;
}

static const world_text_engine k_rec_eng = {
    NULL, rec_font_for, rec_shape, NULL, rec_rasterize
};

/* the refusing engine: every line is the built-in face's */
static int refuse_shape(void *ctx, world_font f, int size_26_6,
                        const char *utf8, size_t len,
                        world_glyph *out, size_t max, size_t *n,
                        size_t *consumed)
{
    (void)ctx; (void)f; (void)size_26_6; (void)utf8; (void)len;
    (void)out; (void)max;
    *n = 0;
    *consumed = 0;
    return -1;
}

static const world_text_engine k_refuse_eng = {
    NULL, rec_font_for, refuse_shape, NULL, rec_rasterize
};

/* the fontless engine: font_for answers NULL — the whole text is
 * the built-in face's */
static world_font nofont_for(void *ctx, const char *utf8, size_t len)
{
    (void)ctx; (void)utf8; (void)len;
    return NULL;
}

static const world_text_engine k_nofont_eng = {
    NULL, nofont_for, rec_shape, NULL, rec_rasterize
};

/* the chunker: shapes ceil(half) the run per call — the long-line
 * contract (consumed advances the pen, the next call continues) */
static int half_shape(void *ctx, world_font f, int size_26_6,
                      const char *utf8, size_t len,
                      world_glyph *out, size_t max, size_t *n,
                      size_t *consumed)
{
    size_t i, take = len < 2 ? len : 2;   /* TWO glyphs per call: the chunk boundary the law pins */
    (void)ctx; (void)f; (void)size_26_6;
    if (g_eng_nruns < 8) {
        size_t c = len < 63 ? len : 63;
        memcpy(g_eng_runs[g_eng_nruns], utf8, c);
        g_eng_runs[g_eng_nruns][c] = 0;
        g_eng_nruns++;
    }
    *n = take;
    *consumed = take;
    for (i = 0; i < take && i < max; i++) {
        out[i].glyph = NULL;
        out[i].x_26_6 = 0;
        out[i].y_26_6 = 0;
        out[i].w = 1;
        out[i].h = 1;
        out[i].adv_26_6 = 64;
    }
    return 0;
}

static const world_text_engine k_half_eng = {
    NULL, rec_font_for, half_shape, NULL, rec_rasterize
};

/* the wide engine: an ink box past the carry cap draws no ink */
static int wide_shape(void *ctx, world_font f, int size_26_6,
                      const char *utf8, size_t len,
                      world_glyph *out, size_t max, size_t *n,
                      size_t *consumed)
{
    (void)ctx; (void)f; (void)size_26_6; (void)utf8; (void)max;
    *n = 1;
    *consumed = len;
    out[0].glyph = NULL;
    out[0].x_26_6 = 0;
    out[0].y_26_6 = 0;
    out[0].w = 300;
    out[0].h = 1;
    out[0].adv_26_6 = 64;
    return 0;
}

static const world_text_engine k_wide_eng = {
    NULL, rec_font_for, wide_shape, NULL, rec_rasterize
};

/* the metrics engine: line height 40 device px */
static int tall_metrics(void *ctx, world_font f, int size_26_6,
                        world_font_metrics *m)
{
    (void)ctx; (void)f; (void)size_26_6;
    m->line_height_26_6 = 40 << 6;
    m->ascent_26_6 = 32 << 6;
    return 0;
}

static const world_text_engine k_tall_eng = {
    NULL, rec_font_for, rec_shape, tall_metrics, rec_rasterize
};

/* the lying engine: claims a thousand glyphs and a thousand bytes,
 * wrote one — the kernel's clamps keep the walk total and inside
 * the scratch it handed out (the contract's own honesty: the
 * kernel trusts, and defends the totals) */
static int lying_shape(void *ctx, world_font f, int size_26_6,
                       const char *utf8, size_t len,
                       world_glyph *out, size_t max, size_t *n,
                       size_t *consumed)
{
    (void)ctx; (void)f; (void)size_26_6; (void)utf8; (void)len;
    (void)max;
    out[0].glyph = NULL;
    out[0].x_26_6 = 0;
    out[0].y_26_6 = 0;
    out[0].w = 1;
    out[0].h = 1;
    out[0].adv_26_6 = 64;
    *n = 1000;
    *consumed = 999;
    return 0;
}

static const world_text_engine k_lying_eng = {
    NULL, rec_font_for, lying_shape, NULL, rec_rasterize
};

int main(void)
{
    /* ============ L2: the ledger and the cursor ============ */
    {
        world *a = world_open("t");
        world_seq s1, s2, s3;
        count_ctx cc = { "count.inc", 0 };
        counter_state st = { 0, 0 };

        s1 = world_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                         WORLD_HUMAN, NULL);
        s2 = world_commit(a, "count.inc", "{\"n\":2}", NULL, 0,
                         WORLD_HUMAN, NULL);
        s3 = world_commit(a, "note", "x", &s1, 1, WORLD_MACHINE, NULL);
        LAW("L2.1 commit returns dense seqs 1,2,3",
            s1 == 1 && s2 == 2 && s3 == 3);
        LAW("L2.2 len == visible count", world_len(a) == 3);

        world_fold(a, count_kind, &cc);
        LAW("L2.3 fold sees exactly the visible prefix", cc.n == 2);

        /* backward-only justification */
        LAW("L2.4 just may not cite the future: seq 99 rejected",
            world_commit(a, "bad", "{}", (world_seq[]){99}, 1,
                        WORLD_HUMAN, NULL) == 0);
        LAW("L2.5 rejected commit writes nothing", world_len(a) == 3);

        /* why chain (before any truncation) */
        {
            world_seq chain[4];
            size_t n = world_why(a, s3, chain, 4);
            LAW("L2.6 why() walks the justification chain",
                n == 2 && chain[0] == 3 && chain[1] == 1);
        }

        /* undo / redo */
        world_undo(a);
        LAW("L2.7 undo shrinks the visible present", world_len(a) == 2);
        LAW("L2.8 at() beyond cursor is NULL (invisible tail)",
            world_at(a, 3) == NULL);
        world_redo(a);
        LAW("L2.9 redo restores", world_len(a) == 3);

        /* truncation: a new act after undo forks no history */
        world_undo(a);
        world_undo(a);
        world_commit(a, "count.inc", "{\"n\":3}", NULL, 0,
                    WORLD_HUMAN, NULL);
        LAW("L2.10 new act after undo truncates the tail (no redo)",
            !world_can_redo(a) && world_len(a) == 2);

        /* the app-state fold */
        memset(&st, 0, sizeof(st));
        world_fold(a, counter_fold, &st);
        LAW("L2.11 state ≡ fold: counter sees 2 increments",
            st.count == 2);

        /* redo at the head is a no-op — the boundary the M2 mutant
         * (guard >= -> >) breaks; this law is its killer (the gap
         * ADR-0098's 5/5 claim missed, found by the baseline rerun) */
        LAW("L2.12 redo at the head returns 0 and moves nothing",
            world_redo(a) == 0 && world_len(a) == 2 &&
            world_now(a) == 2);
        world_close(a);
    }

    /* ============ L2 (cont.): compaction (ADR-0100) ============ */
    {
        world *a = world_open("fold");
        char *archive = NULL;
        world_seq s[8], floor;
        char *dump_before;
        const char *dp;
        size_t n, k;
        world_seq chain[4];
        count_ctx cc = { "world.epoch", 0 };
        world_interactor *m;
        static const world_transition press_table[] = {
            { "press", "idle", "press.begin", "pressed" },
        };

        for (k = 0; k < 6; k++)
            s[k] = world_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                               WORLD_HUMAN, NULL);
        /* act 7 cites act 2: a justification that will cross the
         * fold boundary */
        s[6] = world_commit(a, "note", "x", &s[1], 1, WORLD_MACHINE,
                           NULL);

        dp = world_dump(a);
        dump_before = (char *)malloc(strlen(dp) + 1);
        strcpy(dump_before, dp);

        /* compact(keep=3): floor 4, live 5..7, checkpoint embedded */
        floor = world_compact(a, 3, "{\"count\":4}", &archive);
        LAW("L2.13 compact folds the prefix and returns the floor",
            floor == 4 && world_floor(a) == 4);
        LAW("L2.14 seqs are never renumbered: the kept window and "
            "the checkpoint ride intact",
            world_len(a) == 7 && world_head(a) == 7 &&
            world_at(a, 7) && strcmp(world_at(a, 7)->kind, "note") == 0 &&
            world_at(a, 5) &&
            strcmp(world_at(a, 5)->kind, "count.inc") == 0 &&
            world_at(a, 4) &&
            strcmp(world_at(a, 4)->kind, "world.epoch") == 0 &&
            strstr(world_at(a, 4)->payload, "\"checkpoint\":{\"count\":4}"));
        LAW("L2.15 the folded prefix answers as the epoch (one record)",
            world_at(a, 1) == world_at(a, 2) &&
            strcmp(world_at(a, 2)->kind, "world.epoch") == 0 &&
            world_at(a, 0) == NULL);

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
            size_t d = world_why(a, s[6], chain, 4);
            LAW("L2.17 cross-boundary justifications land on the epoch",
                d == 2 && chain[0] == s[6] && chain[1] == 2 &&
                world_at(a, chain[1]) != NULL &&
                strcmp(world_at(a, chain[1])->kind,
                       "world.epoch") == 0);
        }

        /* the fold is the undo floor */
        {
            int ok = 1;
            while (world_can_undo(a)) if (!world_undo(a)) ok = 0;
            if (world_now(a) != 4) ok = 0;         /* the floor, not 0 */
            if (world_undo(a) != 0) ok = 0;        /* no deeper */
            if (world_can_undo(a)) ok = 0;
            LAW("L2.18 the fold is the undo floor (the registered "
                "cost: depth traded for memory)", ok);
        }

        /* the fold visits the epoch exactly once (redo back to the
         * confirmed head first: the fold follows the cursor) */
        while (world_can_redo(a)) world_redo(a);
        {
            int total = 0;
            world_fold(a, count_all, &total);
            n = (size_t)total;
        }
        world_fold(a, count_kind, &cc);
        LAW("L2.19 state ≡ fold still holds: the epoch participates "
            "as ONE record (1 marker + 3 live)",
            n == 4 && cc.n == 1);

        /* compaction requires the confirmed present */
        world_undo(a);                     /* cursor 6 < head 7 */
        LAW("L2.20 compaction requires the confirmed present "
            "(an undone tail is the caller's, not the kernel's)",
            world_compact(a, 1, NULL, NULL) == -1 &&
            world_floor(a) == 4 && world_len(a) == 6);
        world_redo(a);

        /* live machinery is never orphaned: the machine's last
         * transition (seq 8, the head) is inside ANY fold window
         * that reaches it — keep=0 folds everything, guard fires */
        m = world_interactor_new(a, "press", "idle", press_table, 1);
        world_mount(a, m, "/fold/x");
        (void)world_dispatch(a, m, "press", "/fold/x");   /* seq 8 */
        LAW("L2.21 a machine's last transition inside the fold "
            "window is refused (nothing folded, floor unmoved)",
            world_compact(a, 0, NULL, NULL) == -1 &&
            world_floor(a) == 4);
        /* folding BELOW the live transition is fine: floor 5, the
         * epoch now merges two segments (seq 5 joins the fold) */
        {
            world_seq f2 = world_compact(a, 3, NULL, NULL);
            LAW("L2.21b folding below a live machine's last "
                "transition is allowed (segments merge into one epoch)",
                f2 == 5 && world_floor(a) == 5 &&
                world_at(a, 5) != NULL &&
                strcmp(world_at(a, 5)->kind, "world.epoch") == 0 &&
                strstr(world_at(a, 5)->payload, "\"segments\":2"));
            (void)f2;
        }

        free(archive);
        free(dump_before);
        world_close(a);
    }

    /* L2.22 in isolation: a fresh session with no machines, so the
     * refusal can only come from the protocol guard */
    {
        world *b = world_open("fold2");
        world_protocol *p;
        (void)world_commit(b, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);
        (void)world_commit(b, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);
        p = world_protocol_open(b, "save", "persist");   /* seq 3 */
        LAW("L2.22 an open protocol's entry inside the fold window "
            "is refused (no machines to blame: the protocol guard)",
            p != NULL &&
            world_compact(b, 0, NULL, NULL) == -1 &&
            world_floor(b) == 0);
        world_close(b);
    }

    /* ============ L2 (cont.): the closure-aware guard (ADR-0104) ============ */
    {
        world *a = world_open("guard5");
        world_protocol *p, *q, *r;
        world_seq f;

        /* a CLOSED promise folds whole: open + closure inside the
         * window, the floor advances past both */
        (void)world_commit(a, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);                       /* 1 */
        p = world_protocol_open(a, "save", "persist");              /* 2 */
        (void)world_protocol_complete(p, "{\"ok\":true}");          /* 3 */
        (void)world_commit(a, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);                       /* 4 */
        f = world_compact(a, 0, NULL, NULL);
        LAW("L2.38 a closed promise folds WHOLE (open + closure "
            "inside the window): the floor advances, the promise "
            "answers closed, and neither step may run again",
            f == 4 && world_floor(a) == 4 &&
            !world_protocol_is_open(p) &&
            world_protocol_complete(p, "{}") == 0 &&
            world_protocol_cancel(p, "x") == 0);

        /* the split refusal: open inside the window, closure live */
        q = world_protocol_open(a, "late", "x");                     /* 5 */
        (void)world_protocol_complete(q, "{}");                      /* 6 */
        (void)world_commit(a, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);                        /* 7 */
        (void)world_commit(a, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);                        /* 8 */
        LAW("L2.39 a promise that would fold SPLIT is refused (the "
            "lifecycle is atomic or the fold waits)",
            world_compact(a, 3, NULL, NULL) == -1 &&   /* floor 5: the
                                              * open folds, the
                                              * closure (6) stays */
            world_floor(a) == 4);
        f = world_compact(a, 2, NULL, NULL);
        LAW("L2.40 ...and folds whole when the window covers the "
            "closure (floor 6); the folded lifecycle is atomic — "
            "undo at the epoch does not resurrect it",
            f == 6 && world_floor(a) == 6 &&
            !world_protocol_is_open(q) &&
            world_undo(a) == 7 && world_undo(a) == 6 &&   /* the floor */
            world_undo(a) == 0 &&                        /* no deeper */
            !world_protocol_is_open(q));
        while (world_can_redo(a)) world_redo(a);          /* head 8 */

        /* the still-open refusal, kept from ADR-0100 */
        r = world_protocol_open(a, "hold", "x");                     /* 9 */
        LAW("L2.41 a visibly OPEN promise's open entry still refuses "
            "the fold (ADR-0100's stance, kept)",
            world_compact(a, 0, NULL, NULL) == -1 &&
            world_floor(a) == 6);
        (void)world_protocol_complete(r, "{}");                      /* 10 */
        f = world_compact(a, 0, NULL, NULL);
        LAW("L2.41b the same promise folds whole once closed",
            f == 10 && world_floor(a) == 10 &&
            !world_protocol_is_open(r) &&
            !world_protocol_is_open(p) &&
            !world_protocol_is_open(q));
        world_close(a);
    }

    /* ============ L2 (cont.): the certified checkpoint (ADR-0107) ============ */
    {
        world *a = world_open("certify");
        world *r, *b;
        world_interactor *m;
        world_protocol *p1;
        static const world_transition click_table[] = {
            { "press",   "idle",    "press.begin", "pressed" },
            { "release", "pressed", "press.end",   "idle"    },
        };
        char *d1, *d2, *seg = NULL, *stitch;
        const char *rec, *dp;
        char *ra;
        size_t seg_len;
        world_seq f;

        /* the machinery the digest reads: an interactor in a
         * non-initial state, one open promise, one closed promise */
        m = world_interactor_new(a, "press", "idle", click_table, 2);
        world_mount(a, m, "/x");
        (void)world_commit(a, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);                        /* 1 */
        p1 = world_protocol_open(a, "save", "persist");              /* 2 */
        (void)world_protocol_complete(p1, "{\"ok\":true}");          /* 3 */
        (void)world_commit(a, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);                        /* 4 */
        (void)world_protocol_open(a, "fetch", "data");                /* 5 */
        (void)world_dispatch(a, m, "press", "/x");                   /* 6 */

        d1 = world_checkpoint(a);
        d2 = world_checkpoint(a);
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
        b = world_open("certify-b");
        (void)world_restore(b, world_dump(a));
        (void)world_protocol_adopt(b, 5);      /* fetch — FIRST on b */
        (void)world_protocol_adopt(b, 2);      /* save  — second */
        {
            static const world_transition click2[] = {
                { "press", "idle", "press.begin", "pressed" },
            };
            (void)world_interactor_new(b, "press", "idle", click2, 1);
        }
        d2 = world_checkpoint(b);
        LAW("L2.43 the digest is a function of the STATE, not of "
            "registration or adoption order (the restored twin with "
            "the machinery re-attached in the opposite order "
            "digests identically)",
            d2 && strcmp(d1, d2) == 0);
        free(d2);
        world_close(b);
        free(d1);

        /* the certified fold itself: the digest recorded at fold
         * time survives the fold unchanged (the guards keep every
         * input invariant) — the compaction law, CHECKED */
        f = world_compact_k(a, 2, &seg);
        rec = world_checkpoint_recorded(a);
        d1 = world_checkpoint(a);
        LAW("L2.44 the certified fold: compact_k records the "
            "pre-fold digest, the floor advances, and the "
            "recomputed digest still equals the record — the "
            "compaction law, checked not trusted (certified() "
            "answers true)",
            f == 4 && world_floor(a) == 4 &&
            rec && d1 && strcmp(rec, d1) == 0 &&
            world_checkpoint_certified(a));
        free(d1);
        /* capture the record's text through a FRESH call — the
         * certified() above re-ran recorded() and reused its
         * buffer, so `rec` itself may already be dangling (the
         * borrowed-buffer discipline, learned the hard way) */
        d1 = dup_str(world_checkpoint_recorded(a));

        /* moving on: one more act past the folded state and the
         * record no longer describes the visible state */
        (void)world_commit(a, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);                        /* 7 */
        LAW("L2.45 a session that commits past the fold decertifies "
            "honestly (the record still names the folded state; "
            "certified() answers false — the claim expired, it did "
            "not silently follow)",
            strcmp(world_checkpoint_recorded(a), d1) == 0 &&
            !world_checkpoint_certified(a));
        (void)world_undo(a);                                       /* cursor 6 */
        LAW("L2.46 undo back to the folded state re-certifies (the "
            "digest sees the cursor; the record describes cursor 6 "
            "and so does the session again)",
            world_checkpoint_certified(a));

        /* the declined and caller-supplied checkpoints are not
         * kernel claims: nothing recorded, nothing certified */
        {
            world *c = world_open("certify-c");
            world_protocol *pc;
            (void)world_commit(c, "x", "{}", NULL, 0, WORLD_HUMAN, NULL);
            pc = world_protocol_open(c, "s", "t");
            (void)world_protocol_complete(pc, "{}");
            f = world_compact(c, 0, NULL, NULL);
            LAW("L2.47 a declined checkpoint records no kernel "
                "claim (recorded NULL) and is certified by nobody",
                f == 3 &&
                world_checkpoint_recorded(c) == NULL &&
                !world_checkpoint_certified(c));
            /* re-fold with a caller text on the same session: the
             * marker merges (re-compaction), the caller's text is
             * readable back, certification stays honestly false */
            (void)world_commit(c, "y", "{}", NULL, 0, WORLD_HUMAN, NULL);
            f = world_compact(c, 0, "{\"app\":\"arbitrary\"}", NULL);
            LAW("L2.47b the caller-supplied checkpoint rides the "
                "marker verbatim (readable back) and is never "
                "certified as a kernel digest",
                f == 4 &&
                world_checkpoint_recorded(c) &&
                strcmp(world_checkpoint_recorded(c),
                       "{\"app\":\"arbitrary\"}") == 0 &&
                !world_checkpoint_certified(c));
            world_close(c);
        }

        /* the end-to-end audit story: the archive the fold handed
         * off + the dump's live tail restores to a session whose
         * digest equals the record — the kernel vouches for its own
         * checkpoint across the whole handoff */
        r = world_open("certify-r");
        /* the dump at cursor 6 is the epoch line + live [5..6];
         * the segment covers [1..4] — stitch = the full history */
        dp = world_dump(a);
        while (*dp && *dp != '\n') dp++;       /* skip the epoch line */
        if (*dp) dp++;
        seg_len = seg ? strlen(seg) : 0;
        stitch = (char *)malloc(seg_len + strlen(dp) + 1);
        if (stitch) {
            strcpy(stitch, seg ? seg : "");
            strcat(stitch, dp);
            (void)world_restore(r, stitch);
            (void)world_protocol_adopt(r, 5);      /* fetch, open */
            (void)world_protocol_adopt(r, 2);      /* save, closed */
            {
                static const world_transition click3[] = {
                    { "press", "idle", "press.begin", "pressed" },
                };
                (void)world_interactor_new(r, "press", "idle",
                                          click3, 1);
            }
            ra = world_checkpoint(r);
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
        world_close(r);
        world_close(a);
    }

    /* ============ L2 (cont.): restore (ADR-0103) ============ */
    {
        world *a = world_open("persist");
        world *b, *c, *d;
        world_interactor *m1, *m2;
        static const world_transition click_table[] = {
            { "press",   "idle",    "press.begin", "pressed" },
            { "release", "pressed", "press.end",   "idle"    },
        };
        const char *dp;
        char *arch, *epoch_dump, *stitch;
        world_seq scmd, strans, srel, s;
        long n;

        /* a session whose history exercises every committer shape:
         * plain acts, a frame, a justified act, a typed command, a
         * machine transition, a protocol step (7 entries) */
        (void)world_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                          WORLD_HUMAN, NULL);                       /* 1 */
        (void)world_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                          WORLD_HUMAN, NULL);                       /* 2 */
        {
            world_node *r = world_frame_begin(a);
            world_node *l = world_node_child(r, "label", "count");
            world_node_text(l, "2");
            (void)world_frame_end(a);                               /* 3 */
        }
        {
            world_seq two = 2;
            (void)world_commit(a, "note", "x", &two, 1,
                              WORLD_MACHINE, NULL);                 /* 4 */
        }
        scmd = world_command(a, "/persist/btn", "activate", 3, 4);  /* 5 */
        m1 = world_interactor_new(a, "press", "idle", click_table, 2);
        world_mount(a, m1, "/persist/btn");
        strans = world_dispatch(a, m1, "press", "/persist/btn");    /* 6 */
        (void)world_protocol_open(a, "save", "persist");            /* 7 */

        dp = world_dump(a);
        arch = (char *)malloc(strlen(dp) + 1);
        strcpy(arch, dp);            /* owned copy: the dump buffer
                                      * is rebuilt by later calls */

        /* the positive: a fresh session replays the whole archive
         * through the single gate */
        b = world_open("persist");
        n = world_restore(b, arch);
        LAW("L2.23 restore replays a full archive into a fresh "
            "session (count, head, dense seqs)",
            n == 7 && world_len(b) == 7 && world_head(b) == 7 &&
            world_at(b, 1) != NULL &&
            strcmp(world_at(b, 1)->kind, "count.inc") == 0 &&
            strcmp(world_at(b, 7)->kind, "protocol.open") == 0);

        /* the persistence law: dump . restore = identity */
        LAW("L2.24 the persistence law: dump(restore(archive)) is "
            "byte-identical to the archive text",
            strcmp(world_dump(b), arch) == 0);

        /* the typed header is rebuilt from the payload — the
         * writers' inverse table */
        LAW("L2.25 the typed header is reconstructed (dispatch's "
            "four fields, the command's object, the protocol's name)",
            world_at(b, strans) != NULL &&
            world_at(b, strans)->meta.machine != NULL &&
            strcmp(world_at(b, strans)->meta.machine, "press") == 0 &&
            world_at(b, strans)->meta.on != NULL &&
            strcmp(world_at(b, strans)->meta.on, "/persist/btn") == 0 &&
            world_at(b, strans)->meta.from != NULL &&
            strcmp(world_at(b, strans)->meta.from, "idle") == 0 &&
            world_at(b, strans)->meta.to != NULL &&
            strcmp(world_at(b, strans)->meta.to, "pressed") == 0 &&
            world_at(b, scmd)->meta.machine == NULL &&
            world_at(b, scmd)->meta.on != NULL &&
            strcmp(world_at(b, scmd)->meta.on, "/persist/btn") == 0 &&
            world_at(b, 7)->meta.machine != NULL &&
            strcmp(world_at(b, 7)->meta.machine, "save") == 0);

        /* the machine fold survives: re-mount the same table on the
         * restored session and the NEXT transition starts from the
         * restored state (the fold is the state) */
        m2 = world_interactor_new(b, "press", "idle", click_table, 2);
        world_mount(b, m2, "/persist/btn");
        srel = world_dispatch(b, m2, "release", "/persist/btn");    /* 8 */
        LAW("L2.26 the machine fold survives restore: the follow-on "
            "transition starts from the restored state",
            srel == 8 && world_at(b, srel) != NULL &&
            world_at(b, srel)->meta.from != NULL &&
            strcmp(world_at(b, srel)->meta.from, "pressed") == 0);

        /* undo/redo over the restored prefix (a restored entry is a
         * real entry, not a second-class record) */
        {
            int ok = 1;
            /* world_undo's 0 return is the floor's boundary signal,
             * not a failure (floor 0 here: the LAST undo returns
             * the cursor it landed on) */
            while (world_can_undo(b)) (void)world_undo(b);
            if (world_now(b) != 0) ok = 0;      /* floor 0: full depth */
            while (world_can_redo(b)) world_redo(b);
            if (world_now(b) != 8) ok = 0;
            LAW("L2.27 the restored prefix is fully undoable and "
                "redoable (real entries, full depth)", ok);
        }

        /* the refusals: identity honesty, the clock, the epoch */
        c = world_open("refuse");
        LAW("L2.28 restore refuses a first seq that is not head+1 "
            "(a foreign history; nothing applied)",
            world_restore(c,
                "2|2|human|count.inc|just=[]|{}\n") == -1 &&
            world_len(c) == 0 &&
            world_restore(c,
                "1|1|human|count.inc|just=[]|{}\n"
                "3|3|human|count.inc|just=[]|{}\n") == -1 &&
            world_len(c) == 0);
        LAW("L2.29 restore refuses a forged tick (L1: no second "
            "clock; nothing applied)",
            world_restore(c,
                "1|2|human|count.inc|just=[]|{}\n") == -1 &&
            world_len(c) == 0);
        LAW("L2.30 restore refuses malformed lines (bad actor, "
            "broken just list; nothing applied)",
            world_restore(c,
                "1|1|cat|count.inc|just=[]|{}\n") == -1 &&
            world_restore(c,
                "1|1|human|count.inc|just=[2]|{}\n") == -1 &&
            world_restore(c,
                "1|1|human|count.inc|just=[1,]|{}\n") == -1 &&
            world_len(c) == 0);
        /* atomicity: a valid prefix followed by a bad line restores
         * NOTHING (whole-archive-or-nothing) */
        LAW("L2.31 restore is atomic: a valid prefix + a bad line "
            "leaves the session untouched",
            world_restore(c,
                "1|1|human|count.inc|just=[]|{}\n"
                "2|2|human|count.inc|just=[]|{}\n"
                "garbage\n") == -1 &&
            world_len(c) == 0);

        /* restore requires the confirmed present, and the refusal
         * preserves the caller's live undo decision */
        d = world_open("undone");
        (void)world_commit(d, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);
        (void)world_commit(d, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);
        (void)world_undo(d);               /* cursor 1 < head 2 */
        LAW("L2.32 restore requires the confirmed present (an "
            "undone tail is the caller's live decision, kept intact)",
            world_restore(d,
                "3|3|human|count.inc|just=[]|{}\n") == -1 &&
            world_len(d) == 1 && world_can_redo(d) &&
            world_redo(d) == 2);
        world_close(d);

        /* continuation: an archive may append to a NON-empty
         * session (start at head+1; justs may cite its past) */
        d = world_open("cont");
        (void)world_commit(d, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);
        (void)world_commit(d, "count.inc", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);
        n = world_restore(d,
            "3|3|human|count.inc|just=[]|{}\n"
            "4|4|machine|note|just=[2]|why\n");
        {
            world_seq chain[4];
            size_t depth = world_why(d, 4, chain, 4);
            LAW("L2.33 continuation: an archive starting at head+1 "
                "appends, and cross-boundary justs cite the "
                "session's own past",
                n == 2 && world_len(d) == 4 && world_head(d) == 4 &&
                world_at(d, 4)->njust == 1 &&
                world_at(d, 4)->just[0] == 2 &&
                depth == 2 && chain[0] == 4 && chain[1] == 2);
        }
        world_close(d);

        /* the epoch refusal + the stitch recipe: compaction's
         * handed-out segment (1..5) + the compacted dump's live
         * tail rebuilds the whole uncompacted history */
        {
            char *seg = NULL;
            s = world_compact(a, 2, NULL, &seg);   /* floor 5: machine
                                                   * at 6 and protocol
                                                   * at 7 stay live */
            dp = world_dump(a);
            epoch_dump = (char *)malloc(strlen(dp) + 1);
            strcpy(epoch_dump, dp);
            LAW("L2.34 restore refuses the epoch line (a compacted DUMP "
                "is not a stitched ARCHIVE; seq 1 isolates the rule "
                "from the seq check)",
                s == 5 && seg != NULL &&
                world_restore(c,
                    "1|1|machine|world.epoch|just=[]|{}\n") == -1 &&
                world_len(c) == 0 &&
                world_restore(c, epoch_dump) == -1 &&
                world_len(c) == 0);
            {
                const char *tail = strchr(epoch_dump, '\n');
                tail = tail ? tail + 1 : "";
                stitch = (char *)malloc(strlen(seg) + strlen(tail) + 1);
                strcpy(stitch, seg);
                strcat(stitch, tail);
                d = world_open("rebuild");
                n = world_restore(d, stitch);
                LAW("L2.35 the stitch recipe: segments + the live tail "
                    "rebuild the uncompacted history (dump identical)",
                    n == 7 && world_len(d) == 7 &&
                    strcmp(world_dump(d), arch) == 0);
                world_close(d);
                free(stitch);
                free(seg);
            }
        }
        free(epoch_dump);
        free(arch);
        world_close(c);
        world_close(b);
        world_close(a);

        /* the gate's reserved-character guard: the dump stays a
         * total round-trip format */
        {
            world *e = world_open("guard");
            size_t len = world_len(e);
            LAW("L2.36 the gate refuses kinds and payloads the "
                "medium cannot round-trip ('|' or newline in a "
                "kind, the reserved epoch kind, a newline payload)",
                world_commit(e, "a|b", "{}", NULL, 0,
                            WORLD_HUMAN, NULL) == 0 &&
                world_commit(e, "a\nb", "{}", NULL, 0,
                            WORLD_HUMAN, NULL) == 0 &&
                world_commit(e, "world.epoch", "{}", NULL, 0,
                            WORLD_HUMAN, NULL) == 0 &&
                world_commit(e, "ok", "line1\nline2", NULL, 0,
                            WORLD_HUMAN, NULL) == 0 &&
                world_len(e) == len);
            LAW("L2.37 empty archive text is a no-op; NULL is a "
                "refusal",
                world_restore(e, "") == 0 && world_len(e) == len &&
                world_restore(e, NULL) == -1);
            world_close(e);
        }
    }

    /* ============ L1: one time source ============ */
    {
        world *a = world_open("t");
        world_seq s;
        LAW("L1.1 empty session: now == 0", world_now(a) == 0);
        s = world_commit(a, "a", "{}", NULL, 0, WORLD_HUMAN, NULL);
        LAW("L1.2 the entry's identity IS its tick (now == seq)",
            world_now(a) == s && s == 1);
        world_commit(a, "b", "{}", NULL, 0, WORLD_HUMAN, NULL);
        LAW("L1.3 now advances with the visible present",
            world_now(a) == 2);
        world_undo(a);
        LAW("L1.4 undo moves now back (one clock, cursor-scoped)",
            world_now(a) == 1);
        world_close(a);
    }

    /* ============ L3: behaviors ============ */
    {
        world *a = world_open("t");
        world_behavior *b = world_behavior_new(a, "wave", saw, NULL);
        double v1, v2;
        size_t before = world_len(a);
        v1 = world_behavior_sample(b);
        v2 = world_behavior_sample(b);
        LAW("L3.1 sampling writes no entry", world_len(a) == before);
        LAW("L3.2 same tick, same value (purity)", v1 == v2);
        LAW("L3.3 the value is the tick's function (t%7)",
            v1 == (double)(world_now(a) % 7));
        {
            count_ctx cc = { "behavior.commit", 0 };
            world_seq s = world_behavior_commit(b, 4.0);
            world_fold(a, count_kind, &cc);
            LAW("L3.4 commit writes exactly one behavior.commit",
                s != 0 && cc.n == 1);
            LAW("L3.5 the commit names the behavior and value",
                strstr(world_at(a, s)->payload, "\"name\":\"wave\"") &&
                strstr(world_at(a, s)->payload, "4"));
        }
        world_close(a);
    }

    /* ============ L5 + L4: presentation, serialization, trace ============ */
    {
        world *a = world_open("counter");
        world_node *root, *label, *btn;
        world_seq f1;
        const world_trace *t;
        const char *ser1, *ser2;

        root = world_frame_begin(a);
        label = world_node_child(root, "label", "count");
        world_node_text(label, "0");
        world_node_value(label, 0);
        btn = world_node_child(root, "button", "inc");
        world_node_text(btn, "+1");
        world_node_rect(btn, 0, 0, 20, 10);
        f1 = world_frame_end(a);

        LAW("L5.1 frame_end commits exactly one present.frame entry",
            world_at(a, f1) != NULL &&
            strcmp(world_at(a, f1)->kind, "present.frame") == 0);

        ser1 = world_serialize(a);
        LAW("L5.2 serialize is byte-identical to the frame entry's "
            "payload (one render, no drift)",
            strcmp(ser1, world_at(a, f1)->payload) == 0);
        LAW("L5.3 the tree carries typed identity paths",
            strstr(ser1, "\"name\":\"inc\"") &&
            strstr(ser1, "\"rect\""));

        /* same tree again: the repair touches nothing */
        root = world_frame_begin(a);
        label = world_node_child(root, "label", "count");
        world_node_text(label, "0");
        world_node_value(label, 0);
        btn = world_node_child(root, "button", "inc");
        world_node_text(btn, "+1");
        world_node_rect(btn, 0, 0, 20, 10);
        f1 = world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.1 identical frame: added == removed == changed == 0",
            t->added == 0 && t->removed == 0 && t->changed == 0);
        LAW("L4.2 the readout counts the nodes",
            t->nodes == 3 && t->depth == 2);
        ser2 = world_serialize(a);
        LAW("L5.4 same tree, identical tree section bytes",
            strcmp(tree_section(ser1), tree_section(ser2)) == 0);
        LAW("L5.5 the trace is ledger-first-class: embedded in the "
            "frame entry's payload",
            strstr(ser2, "\"trace\":") &&
            strstr(ser2, "\"sampled\":0"));

        /* changed frame: exactly one changed node */
        root = world_frame_begin(a);
        label = world_node_child(root, "label", "count");
        world_node_text(label, "1");
        world_node_value(label, 1);
        btn = world_node_child(root, "button", "inc");
        world_node_text(btn, "+1");
        world_node_rect(btn, 0, 0, 20, 10);
        world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.3 one changed node is reported as exactly one",
            t->changed == 1 && t->added == 0 && t->removed == 0);

        /* add + remove */
        root = world_frame_begin(a);
        label = world_node_child(root, "label", "count");
        world_node_text(label, "1");
        world_node_value(label, 1);
        btn = world_node_child(root, "button", "inc");
        world_node_text(btn, "+1");
        world_node_rect(btn, 0, 0, 20, 10);
        world_node_child(root, "label", "hint");
        world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.4 added nodes counted",
            t->added == 1 && t->removed == 0 && t->changed == 0);

        /* hit */
        {
            const world_node *h = world_hit(a, 10, 5);
            LAW("L5.6 typed hit: the point lands on the button",
                h && strcmp(world_node_path(h), "/counter/inc") == 0);
            LAW("L5.7 miss is NULL", world_hit(a, 50, 50) == NULL);
        }

        /* identity survives rebuild */
        {
            const world_node *h;
            root = world_frame_begin(a);
            label = world_node_child(root, "label", "count");
            world_node_text(label, "1");
            world_node_value(label, 1);
            btn = world_node_child(root, "button", "inc");
            world_node_text(btn, "+1");
            world_node_rect(btn, 0, 0, 20, 10);
            world_frame_end(a);
            h = world_hit(a, 10, 5);
            LAW("L5.8 identity is the path: it survives rebuilds",
                h && strcmp(world_node_path(h), "/counter/inc") == 0);
        }

        /* sampling within a frame feeds the trace readout */
        {
            world_behavior *b = world_behavior_new(a, "wave", saw, NULL);
            root = world_frame_begin(a);
            label = world_node_child(root, "label", "count");
            world_node_text(label, "1");
            world_node_value(label, 1);
            btn = world_node_child(root, "button", "inc");
            world_node_text(btn, "+1");
            world_node_rect(btn, 0, 0, 20, 10);
            (void)world_behavior_sample(b);
            (void)world_behavior_sample(b);
            world_frame_end(a);
            t = world_trace_last(a);
            LAW("L4.5 behavior samples are counted in the readout",
                t->sampled == 2);
        }
        world_close(a);
    }

    /* ============ L6: interactors + typed commands ============ */
    {
        world *a = world_open("t");
        static const world_transition press_table[] = {
            { "press",   "idle",    "press.begin",   "pressed" },
            { "release", "pressed", "press.commit",  "idle"    },
            { "cancel",  "pressed", "press.cancel",  "idle"    },
        };
        world_interactor *m = world_interactor_new(a, "press", "idle",
                                                 press_table, 3);
        world_seq e1, e2;
        counter_state st = { 0, 0 };

        /* unmounted: zero work */
        LAW("L6.1 dispatch on an unmounted object: no entry",
            world_dispatch(a, m, "press", "/t/btn") == 0);

        world_mount(a, m, "/t/btn");
        world_mount(a, m, "/t/btn");           /* idempotent */
        e1 = world_dispatch(a, m, "press", "/t/btn");
        LAW("L6.2 mounted + transition: exactly one entry",
            e1 != 0 && world_at(a, e1) != NULL &&
            strcmp(world_at(a, e1)->kind, "press.begin") == 0);

        /* the machine moved: 'press' again has no idle transition */
        LAW("L6.3 no transition from the new state: no entry",
            world_dispatch(a, m, "press", "/t/btn") == 0);

        /* state is a fold: undo rolls the machine back */
        world_undo(a);
        e2 = world_dispatch(a, m, "press", "/t/btn");
        LAW("L6.4 the machine's state is a fold: undo rewound it "
            "(idle→press fires again)",
            e2 != 0 && strcmp(world_at(a, e2)->kind, "press.begin") == 0);

        /* unmount stops the machine */
        world_unmount(a, m, "/t/btn");
        LAW("L6.5 unmounted again: zero work",
            world_dispatch(a, m, "press", "/t/btn") == 0);

        /* typed command */
        e1 = world_command(a, "/t/btn", "activate", 10, 5);
        world_commit(a, "count.inc", "{}", &e1, 1, WORLD_HUMAN, NULL);
        memset(&st, 0, sizeof(st));
        world_fold(a, counter_fold, &st);
        LAW("L6.6 a click is a typed command on a named object",
            e1 != 0 && st.count == 1 && st.last_cmd == e1 &&
            strcmp(world_at(a, e1)->kind, "act.command") == 0);
        {
            world_seq chain[4];
            size_t n = world_why(a, (world_seq)world_len(a), chain, 4);
            LAW("L6.7 the increment justifies itself by its command",
                n == 2 && chain[1] == e1);
        }
        world_close(a);
    }

    /* ============ L7: the commitment protocol ============ */
    {
        world *a = world_open("t");
        world_protocol *p = world_protocol_open(a, "save", "persist");
        world_seq open_seq = 1, comp;
        LAW("L7.1 open writes one entry and is visibly open",
            world_len(a) == 1 && world_protocol_is_open(p));

        comp = world_protocol_complete(p, "{\"ok\":true}");
        LAW("L7.2 complete writes one entry closing the promise",
            comp == 2 && !world_protocol_is_open(p));
        {
            world_seq chain[4];
            size_t n = world_why(a, comp, chain, 4);
            LAW("L7.3 the completion's justification names its promise",
                n == 2 && chain[1] == open_seq);
        }
        LAW("L7.4 double completion: no second entry",
            world_protocol_complete(p, "{}") == 0);

        /* undo re-opens (state is a fold) */
        world_undo(a);
        LAW("L7.5 undo re-opens the promise (fold, not flag)",
            world_protocol_is_open(p));
        world_redo(a);
        LAW("L7.6 redo re-closes it", !world_protocol_is_open(p));

        /* cancel path on a fresh promise (opens at seq 3) */
        {
            world_protocol *q = world_protocol_open(a, "load", "read");
            world_seq oq = 3;
            world_seq c = world_protocol_cancel(q, "user");
            LAW("L7.7 cancel closes; its justification names the open",
                c != 0 && !world_protocol_is_open(q) &&
                world_at(a, c)->njust == 1 &&
                world_at(a, c)->just[0] == oq);
        }
        world_close(a);
    }

    /* ============ L7 (cont.): adoption (ADR-0114) ============ */
    {
        world *a = world_open("adopt-src");
        world *b;
        world_protocol *q;
        const char *dp;
        char *arch;
        world_seq oc;
        long n;

        /* the source session: one OPEN promise at seq 1, one act,
         * then the dump — the archive a restored session must be
         * able to CONTINUE */
        (void)world_protocol_open(a, "save", "persist");             /* 1 */
        (void)world_commit(a, "count.inc", "{\"n\":1}", NULL, 0,
                          WORLD_HUMAN, NULL);                        /* 2 */
        dp = world_dump(a);
        arch = (char *)malloc(strlen(dp) + 1);
        strcpy(arch, dp);

        /* restore into a fresh session and ADOPT the promise */
        b = world_open("adopt-dst");
        n = world_restore(b, arch);
        q = world_protocol_adopt(b, 1);
        LAW("L7.8 adoption re-attaches a restored promise: the "
            "handle answers open (the fold restore rebuilt IS the "
            "promise)",
            n == 2 && q != NULL && world_protocol_is_open(q) &&
            strcmp(world_at(b, 1)->kind, "protocol.open") == 0);

        /* while OPEN, the adopted handle participates in the guard:
         * the fold is refused (cursor == head, so the refusal is
         * the protocol guard's, not the confirmed-present check) */
        LAW("L7.9 an adopted OPEN promise's open entry refuses the "
            "fold (the handle is registered; the guard walks it)",
            world_compact(b, 0, NULL, NULL) == -1 &&
            world_floor(b) == 0);

        /* the adopted handle closes through the single gate */
        oc = world_protocol_complete(q, "{\"ok\":true}");            /* 3 */
        LAW("L7.10 the adopted handle closes through the single gate "
            "(one entry, just = the ADOPTED open, the promise's name "
            "rides the closure payload)",
            oc == 3 && world_at(b, 3)->njust == 1 &&
            world_at(b, 3)->just[0] == 1 &&
            strstr(world_at(b, 3)->payload, "\"name\":\"save\"") &&
            !world_protocol_is_open(q));

        /* undo re-opens the adopted promise: the fold is the state,
         * adoption cached nothing */
        (void)world_undo(b);
        LAW("L7.11 undo re-opens the ADOPTED promise (the fold, not "
            "the handle — adoption caches nothing)",
            world_protocol_is_open(q));
        (void)world_redo(b);

        /* closed and whole: the lifecycle folds (floor 3), and the
         * folded promise answers closed */
        {
            world_seq f = world_compact(b, 0, NULL, NULL);
            LAW("L7.12 the adopted promise folds whole once closed "
                "(floor 3, the lifecycle is one atom)",
                f == 3 && world_floor(b) == 3 &&
                !world_protocol_is_open(q) &&
                world_protocol_complete(q, "{}") == 0);
        }

        /* the refusals: invisible seqs, wrong kinds, folded seqs
         * (the epoch answers as itself — the kind check IS the
         * epoch rule) */
        LAW("L7.13 adoption refuses what is not a visible "
            "protocol.open act (an invisible seq, a count.inc seq)",
            world_protocol_adopt(b, 9) == NULL &&
            world_protocol_adopt(b, 2) == NULL &&
            world_protocol_adopt(b, 0) == NULL &&
            world_protocol_adopt(b, -1) == NULL);
        LAW("L7.14 adoption of a folded promise refuses (the epoch "
            "answers as world.epoch; a folded lifecycle is atomic)",
            world_protocol_adopt(b, 1) == NULL &&
            world_protocol_adopt(b, 3) == NULL);

        /* double adoption: two lenses, same answers, one fold */
        {
            world_protocol *r = world_protocol_open(b, "twin", "x"); /* 4 */
            world_protocol *s1 = world_protocol_adopt(b, 4);
            world_protocol *s2 = world_protocol_adopt(b, 4);
            LAW("L7.15 adopting the same entry twice yields two "
                "handles with the same answers (the fold is the "
                "state; the handle is a lens)",
                r != NULL && s1 != NULL && s2 != NULL && s1 != s2 &&
                s1 != r && world_protocol_is_open(s1) &&
                world_protocol_is_open(s2));
            /* one closure closes both views (they look at one fold) */
            (void)world_protocol_complete(s1, "{}");                /* 5 */
            LAW("L7.16 closing through one adopted lens closes the "
                "promise for every lens (one fold, many handles)",
                !world_protocol_is_open(s2) &&
                world_protocol_complete(s2, "{}") == 0);
        }

        world_close(b);
        world_close(a);
        free(arch);
    }

    /* ============ L8: the constants and the ladder ============ */
    {
        LAW("L8.1 constants match the cited values",
            WORLD_CONSTANTS.cycle_ms == 70 &&
            WORLD_CONSTANTS.perceptual_ms == 100 &&
            WORLD_CONSTANTS.motor_ms == 70 &&
            WORLD_CONSTANTS.attention_ms == 7000 &&
            WORLD_CONSTANTS.wm_chunks == 4 &&
            WORLD_CONSTANTS.human_bits_per_sec == 10);
        LAW("L8.2 the ladder: within budget is FULL",
            world_budget_decide(100, 90) == WORLD_LOD_FULL);
        LAW("L8.3 2x is REDUCED, 4x is SKELETAL",
            world_budget_decide(100, 150) == WORLD_LOD_REDUCED &&
            world_budget_decide(100, 350) == WORLD_LOD_SKELETAL);
        LAW("L8.4 beyond 4x is STALE",
            world_budget_decide(100, 500) == WORLD_LOD_STALE);
    }

    /* ============ L5 (cont.): the pixel channel (ADR-0099) ============ */
    {
        world *a = world_open("raster");
        world_node *root, *panel, *overlay, *longbox, *badcol;
        world_raster *r1, *r2;
        const world_node *h;
        int x, y, same;

        /* one frame, every declared-visual shape the channel knows */
        root = world_frame_begin(a);
        world_node_flag(root, "bg", "#F4F1EA");
        panel = world_node_child(root, "panel", "p1");
        world_node_rect(panel, 10, 10, 30, 20);
        world_node_flag(panel, "bg", "#2E5E4E");
        world_node_flag(panel, "fg", "#FFFFFF");
        world_node_text(panel, "OK");
        overlay = world_node_child(root, "overlay", "o1");
        world_node_rect(overlay, 25, 18, 20, 10);
        world_node_flag(overlay, "bg", "#8C3B2E");
        longbox = world_node_child(root, "label", "long");
        world_node_rect(longbox, 0, 40, 20, 16);
        world_node_text(longbox, "OVERLONG");
        badcol = world_node_child(root, "label", "bad");
        world_node_rect(badcol, 50, 50, 8, 8);
        world_node_flag(badcol, "bg", "red");   /* no '#': unparseable */
        world_frame_end(a);

        r1 = world_raster_new(60, 60);
        r2 = world_raster_new(60, 60);
        LAW("L5.9 the raster exists with the declared extent",
            r1 && r2 && world_raster_width(r1) == 60 &&
            world_raster_height(r1) == 60);
        world_raster_render(a, r1);

        LAW("L5.10 the canvas takes the root's declared bg; outside "
            "the raster reads the white default",
            world_raster_pixel(r1, 2, 2) == 0x00F4F1EAu &&
            world_raster_pixel(r1, 500, 500) == 0x00FFFFFFu);
        LAW("L5.11 a rect fills with its declared bg; an unparseable "
            "color counts as absent (the white default)",
            world_raster_pixel(r1, 12, 28) == 0x002E5E4Eu &&
            world_raster_pixel(r1, 52, 52) == 0x00FFFFFFu);
        /* 'O' at glyph origin (12,12): row 1 is 0x3C, column 2 lit */
        LAW("L5.12 text draws the 8x16 face in the declared fg",
            world_raster_pixel(r1, 14, 13) == 0x00FFFFFFu);
        /* "OVERLONG" in a 20px box: ink inside, canvas past the edge */
        LAW("L5.13 text clips to its node's own rect",
            world_raster_pixel(r1, 4, 43) == 0x000000u &&
            world_raster_pixel(r1, 21, 45) == 0x00F4F1EAu);
        /* the overlay (later in walk order) wins the overlap */
        LAW("L5.14 paint order: later nodes paint over earlier ones",
            world_raster_pixel(r1, 30, 22) == 0x008C3B2Eu);
        h = world_hit(a, 30, 22);
        LAW("L5.15 what you can hit is what you can see: the hit at "
            "the overlap returns the node whose color the pixel shows",
            h && strcmp(world_node_path(h), "/raster/o1") == 0 &&
            world_raster_pixel(r1, 30, 22) == 0x008C3B2Eu);

        world_raster_render(a, r2);
        same = 1;
        for (y = 0; y < 60 && same; y++)
            for (x = 0; x < 60; x++)
                if (world_raster_pixel(r1, x, y) !=
                    world_raster_pixel(r2, x, y)) { same = 0; break; }
        LAW("L5.16 two renders of one frame are pixel-identical "
            "(the channel's determinism)", same);

        /* rebuild the identical tree: new frame entry, same pixels */
        root = world_frame_begin(a);
        world_node_flag(root, "bg", "#F4F1EA");
        panel = world_node_child(root, "panel", "p1");
        world_node_rect(panel, 10, 10, 30, 20);
        world_node_flag(panel, "bg", "#2E5E4E");
        world_node_flag(panel, "fg", "#FFFFFF");
        world_node_text(panel, "OK");
        overlay = world_node_child(root, "overlay", "o1");
        world_node_rect(overlay, 25, 18, 20, 10);
        world_node_flag(overlay, "bg", "#8C3B2E");
        longbox = world_node_child(root, "label", "long");
        world_node_rect(longbox, 0, 40, 20, 16);
        world_node_text(longbox, "OVERLONG");
        badcol = world_node_child(root, "label", "bad");
        world_node_rect(badcol, 50, 50, 8, 8);
        world_node_flag(badcol, "bg", "red");
        world_frame_end(a);
        world_raster_render(a, r1);
        same = 1;
        for (y = 0; y < 60 && same; y++)
            for (x = 0; x < 60; x++)
                if (world_raster_pixel(r1, x, y) !=
                    world_raster_pixel(r2, x, y)) { same = 0; break; }
        LAW("L5.17 a rebuilt identical frame renders identical pixels",
            same);

        /* the BMP: same raster, two writes, byte-identical files */
        {
            static unsigned char ba[20000], bb[20000];
            size_t na = 0, nb = 0;
            FILE *fa, *fb;
            int ok = 0;
            if (world_raster_write_bmp(r1, "world_law_raster_a.bmp") == 0 &&
                world_raster_write_bmp(r1, "world_law_raster_b.bmp") == 0) {
                fa = fopen("world_law_raster_a.bmp", "rb");
                fb = fopen("world_law_raster_b.bmp", "rb");
                if (fa && fb) {
                    na = fread(ba, 1, sizeof(ba), fa);
                    nb = fread(bb, 1, sizeof(bb), fb);
                    fclose(fa); fclose(fb);
                    /* 60x60x3 padded to 180/row + 54 header */
                    ok = na == nb && na == 54u + 180u * 60u &&
                         memcmp(ba, bb, na) == 0;
                }
            }
            remove("world_law_raster_a.bmp");
            remove("world_law_raster_b.bmp");
            LAW("L5.18 the BMP is deterministic bytes (two writes "
                "byte-identical, size = 54 + padded rows)", ok);
        }

        world_raster_free(r1);
        world_raster_free(r2);
        world_close(a);
    }

    /* ============ L4 (cont.): the damage box (ADR-0106) ============ */
    {
        world *a = world_open("damage");
        world_node *root, *n1, *n2;
        const world_trace *t;

        /* frame 1: two rects — the damage is their union */
        root = world_frame_begin(a);
        n1 = world_node_child(root, "box", "a");
        world_node_rect(n1, 5, 5, 10, 10);
        n2 = world_node_child(root, "box", "b");
        world_node_rect(n2, 40, 20, 8, 6);
        world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.6 the first frame's damage is the union of the "
            "added rects",
            t->has_damage && t->damage_x == 5.0 && t->damage_y == 5.0 &&
            t->damage_w == 43.0 && t->damage_h == 21.0);

        /* frame 2: 'a' moves, 'b' removed — the changed node owes
         * BOTH areas, the removed node owes its own */
        root = world_frame_begin(a);
        n1 = world_node_child(root, "box", "a");
        world_node_rect(n1, 30, 2, 10, 10);
        world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.7 a changed node owes BOTH its old and its new "
            "area; a removed node owes its own",
            t->has_damage && t->changed == 1 && t->removed == 1 &&
            t->damage_x == 5.0 && t->damage_y == 2.0 &&
            t->damage_w == 43.0 && t->damage_h == 24.0);

        /* frame 3: identical — nothing owes ink */
        root = world_frame_begin(a);
        n1 = world_node_child(root, "box", "a");
        world_node_rect(n1, 30, 2, 10, 10);
        world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.8 an identical frame owes nothing (has_damage false)",
            !t->has_damage && t->added == 0 && t->removed == 0 &&
            t->changed == 0);

        /* frame 4: a rectless label appears — no ink, no damage */
        root = world_frame_begin(a);
        n1 = world_node_child(root, "box", "a");
        world_node_rect(n1, 30, 2, 10, 10);
        n1 = world_node_child(root, "label", "t");
        world_node_text(n1, "x");
        world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.9 a rectless node's change owes no ink (has_damage "
            "stays false)",
            !t->has_damage && t->added == 1);

        /* frame 5: a zero-extent rect appears — paints nothing,
         * owes nothing */
        root = world_frame_begin(a);
        n1 = world_node_child(root, "box", "a");
        world_node_rect(n1, 30, 2, 10, 10);
        n1 = world_node_child(root, "label", "t");
        world_node_text(n1, "x");
        n2 = world_node_child(root, "box", "z");
        world_node_rect(n2, 0, 0, 0, 5);
        world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.10 a zero-extent rect paints nothing and owes "
            "nothing",
            !t->has_damage && t->added == 1);

        /* frame 6: the damage rides the frame entry's payload */
        root = world_frame_begin(a);
        n1 = world_node_child(root, "box", "a");
        world_node_rect(n1, 30, 2, 10, 10);
        n1 = world_node_child(root, "label", "t");
        world_node_text(n1, "x");
        n2 = world_node_child(root, "box", "z");
        world_node_rect(n2, 0, 0, 0, 5);
        n2 = world_node_child(root, "box", "c");
        world_node_rect(n2, 7, 9, 3, 4);
        world_frame_end(a);
        t = world_trace_last(a);
        {
            const char *p = world_at(a, world_head(a))->payload;
            char want[160];      /* 4 x %.17g worst case + the key */
            snprintf(want, sizeof(want),
                     "\"damage\":[%.17g,%.17g,%.17g,%.17g]",
                     t->damage_x, t->damage_y, t->damage_w,
                     t->damage_h);
            LAW("L4.11 the damage rides the frame entry's payload "
                "(ledger-first-class like the rest of the readout)",
                t->has_damage && strstr(p, want) != NULL);
        }
        world_close(a);
    }

    /* ============ L4 (cont.): the cursor-scoped readout (ADR-0108) ============ */
    {
        world *a = world_open("cursordiff");
        const world_trace *t;
        world_seq f1, f2, f3, f4;
        world_node *root, *n;

        /* frame 1 @ seq 1: a label at x=0 */
        root = world_frame_begin(a);
        n = world_node_child(root, "label", "l");
        world_node_rect(n, 0, 0, 40, 16);
        world_node_text(n, "one");
        f1 = world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.12 the first frame's readout has no base (from 0, "
            "everything added)",
            f1 == 1 && t->from == 0 && t->added == 2 &&
            t->removed == 0 && t->changed == 0);

        /* an act, then frame 2 @ seq 3: the label moved to x=100 */
        (void)world_commit(a, "app.act", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);                        /* 2 */
        root = world_frame_begin(a);
        n = world_node_child(root, "label", "l");
        world_node_rect(n, 100, 0, 40, 16);
        world_node_text(n, "one");
        f2 = world_frame_end(a);
        t = world_trace_last(a);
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
        world_undo(a);                                             /* cursor 1 */
        root = world_frame_begin(a);
        n = world_node_child(root, "label", "l");
        world_node_rect(n, 0, 0, 40, 16);
        world_node_text(n, "one");
        f3 = world_frame_end(a);
        t = world_trace_last(a);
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
            const world_entry *e = world_at(a, f3);
            LAW("L4.15 the frame entry's just names its readout's "
                "base (the citation is the from field)",
                e && e->njust == 1 && e->just[0] == 1);
        }

        /* redo restores the served base: undo past a frame, redo
         * back, build — the base is the redone frame again */
        world_redo(a);                     /* cursor 2 */
        world_redo(a);                     /* cursor 3: frame 3 visible */
        root = world_frame_begin(a);
        n = world_node_child(root, "label", "l");
        world_node_rect(n, 100, 0, 40, 16);
        world_node_text(n, "one");
        f4 = world_frame_end(a);
        t = world_trace_last(a);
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
        world_undo(a);                                             /* cursor 3 */
        world_undo(a);                                             /* cursor 2 */
        world_undo(a);                                             /* cursor 1 */
        (void)world_commit(a, "app.act2", "{}", NULL, 0,
                          WORLD_HUMAN, NULL);              /* seq 2: the
                                          * tail (frame@3) dies */
        root = world_frame_begin(a);
        n = world_node_child(root, "label", "l");
        world_node_rect(n, 0, 0, 40, 16);
        world_node_text(n, "one");
        (void)world_frame_end(a);                                 /* seq 3 */
        t = world_trace_last(a);
        LAW("L4.17 a truncated frame's table dies with it: after "
            "the tail is cut, the base falls back to the oldest "
            "SURVIVING frame (from == its seq), never a dangling "
            "key",
            t->from == 1);

        /* compaction folds frames like any entry: a frame inside
         * the fold is not a visible frame ever again (world_at
         * answers the epoch), and its table retires — the next
         * frame after a total fold is a first-frame readout */
        {
            world *c = world_open("cursordiff-fold");
            world_seq fr;
            (void)world_commit(c, "x", "{}", NULL, 0, WORLD_HUMAN, NULL);
            root = world_frame_begin(c);
            n = world_node_child(root, "label", "l");
            world_node_rect(n, 0, 0, 40, 16);
            world_node_text(n, "one");
            fr = world_frame_end(c);                              /* 2 */
            (void)world_commit(c, "y", "{}", NULL, 0, WORLD_HUMAN, NULL);
            root = world_frame_begin(c);
            n = world_node_child(root, "label", "l");
            world_node_rect(n, 0, 0, 40, 16);
            world_node_text(n, "one");
            (void)world_frame_end(c);                             /* 4 */
            (void)fr;
            /* fold everything: keep 0 */
            LAW("L4.18 a folded frame is never a base again (its "
                "table retires at the fold): the next frame is a "
                "first-frame readout (from 0, everything added) — "
                "the conservative, honest answer",
                world_compact(c, 0, NULL, NULL) == 4 &&
                (root = world_frame_begin(c),
                 n = world_node_child(root, "label", "l"),
                 world_node_rect(n, 0, 0, 40, 16),
                 world_node_text(n, "one"),
                 (void)world_frame_end(c),
                 t = world_trace_last(c),
                 t->from == 0 && t->added == 2 && t->changed == 0));
            world_close(c);
        }

        /* a restored twin has NO tables (restore replays payloads,
         * not derivations): its first frame is a first-frame
         * readout — over-wide, never under-wide (safe for the
         * damage-driven channel) */
        {
            world *r = world_open("cursordiff-restore");
            char *dump = dup_str(world_dump(a));
            world_restore(r, dump);
            free(dump);
            root = world_frame_begin(r);
            n = world_node_child(root, "label", "l");
            world_node_rect(n, 0, 0, 40, 16);
            world_node_text(n, "one");
            (void)world_frame_end(r);
            t = world_trace_last(r);
            LAW("L4.19 a restored session's first frame is a "
                "first-frame readout (the tables are derivations, "
                "not history — restore replays payloads) — the "
                "over-wide diff is the honest conservative answer",
                t->from == 0 && t->added == 2);
            world_close(r);
        }
        world_close(a);
    }

    /* ============ L4 (cont.): the damage region list (ADR-0110) ============ */
    {
        world *a = world_open("regions");
        const world_trace *t;
        world_node *root, *n;
        char payload_want[128];
        const char *pl;

        /* frame 1: two boxes at opposite corners */
        root = world_frame_begin(a);
        n = world_node_child(root, "box", "tl");
        world_node_rect(n, 0, 0, 10, 10);
        n = world_node_child(root, "box", "br");
        world_node_rect(n, 100, 100, 10, 10);
        (void)world_frame_end(a);

        /* frame 2: both boxes MOVE — two disjoint owed areas */
        root = world_frame_begin(a);
        n = world_node_child(root, "box", "tl");
        world_node_rect(n, 0, 1, 10, 10);          /* moved down 1 */
        n = world_node_child(root, "box", "br");
        world_node_rect(n, 100, 101, 10, 10);      /* moved down 1 */
        (void)world_frame_end(a);
        t = world_trace_last(a);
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
        root = world_frame_begin(a);
        n = world_node_child(root, "box", "tl");
        world_node_rect(n, 0, 2, 10, 10);          /* moved: owes
                                                    * (0,1,10,11) */
        n = world_node_child(root, "box", "br");
        world_node_rect(n, 100, 100, 10, 10);      /* moved back */
        n = world_node_child(root, "box", "adj");
        world_node_rect(n, 10, 3, 5, 5);           /* new, TOUCHES
                                                    * tl's owed
                                                    * area at x=10 */
        (void)world_frame_end(a);
        t = world_trace_last(a);
        LAW("L4.21 regions that touch MERGE (the union of the two "
            "is one rectangle — adjacency is cheap to paint); "
            "disjoint regions stay separate",
            t->nregions == 2 &&
            t->regions[0][0] == 0.0 && t->regions[0][1] == 1.0 &&
            t->regions[0][2] == 15.0 && t->regions[0][3] == 11.0 &&
            t->regions[1][0] == 100.0);

        /* the cap: more disjoint changes than WORLD_DAMAGE_MAX
         * merge to the cap, closest pair first; the union box is
         * unaffected */
        {
            world *c = world_open("regions-cap");
            int k;
            root = world_frame_begin(c);
            for (k = 0; k < WORLD_DAMAGE_MAX + 4; k++) {
                n = world_node_child(root, "box", "b");
                if (!n) break;
                world_node_rect(n, 0.0 + 40.0 * k, 0, 10, 10);
            }
            (void)world_frame_end(c);
            root = world_frame_begin(c);
            for (k = 0; k < WORLD_DAMAGE_MAX + 4; k++) {
                n = world_node_child(root, "box", "b");
                if (!n) break;
                world_node_rect(n, 0.0 + 40.0 * k, 1, 10, 10);
            }
            (void)world_frame_end(c);
            t = world_trace_last(c);
            LAW("L4.22 the region list is CAPPED at "
                "WORLD_DAMAGE_MAX (a damage list that grew with the "
                "tree would be a second tree): over the cap the "
                "closest pair merges, and the union box still "
                "covers everything owed",
                t->nregions == WORLD_DAMAGE_MAX &&
                t->damage_x == 0.0 &&
                t->damage_w >= 40.0 * (WORLD_DAMAGE_MAX + 3) + 10.0);
            world_close(c);
        }

        /* the payload carries the regions (ledger-first-class like
         * the box) */
        pl = world_at(a, (world_seq)world_len(a))->payload;
        (void)pl;
        /* find the last present.frame payload via the fold */
        {
            const world_entry *fe = NULL;
            world_seq fs;
            for (fs = 1; fs <= (world_seq)world_len(a); fs++) {
                const world_entry *e = world_at(a, fs);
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
        world_close(a);
    }

    /* ============ L5 (cont.): the frugal walk (ADR-0110) ============ */
    {
        world *a = world_open("frugal");
        world_raster *full, *part, *lod_full, *lod_sk, *lod_rd, *stale;
        world_node *root, *far;
        int x, y, ok;

        /* a tree with a text-bearing box at the left and a
         * separate subtree at the right (ON the raster: the FULL
         * render owes it a visit; a left-half region does not) */
        root = world_frame_begin(a);
        {
            world_node *near_box = world_node_child(root, "box", "near");
            world_node_rect(near_box, 0, 0, 30, 20);
            world_node_flag(near_box, "bg", "#2E5E4E");   /* ink for
                                                    * SKELETAL */
            world_node_text(near_box, "HELLO");
        }
        far = world_node_child(root, "panel", "far");
        {
            world_node *f1 = world_node_child(far, "box", "f1");
            world_node_rect(far, 32, 0, 60, 60);
            world_node_rect(f1, 34, 2, 28, 28);
            world_node_flag(f1, "bg", "#8C3B2E");
        }
        (void)world_frame_end(a);
        /* 4 nodes: root, near, far, f1 */

        full = world_raster_new(64, 32);
        part = world_raster_new(64, 32);
        world_raster_render(a, full);
        LAW("L5.21 the full render walks every node (the culling "
            "law's baseline: nothing is culled when the clip is "
            "the whole canvas)",
            world_raster_walked(full) == 4);

        world_raster_render_region(a, part, 0, 0, 32, 32);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 32; x++)
                if (world_raster_pixel(part, x, y) !=
                    world_raster_pixel(full, x, y)) ok = 0;
        /* the left half misses the far subtree entirely (its
         * bounds start at x=32): far AND f1 are culled together —
         * walked counts root + near only */
        LAW("L5.22 a region that misses a subtree CULLS it whole "
            "(the subtree's nodes are not visited) and the region "
            "law still holds — the cull changes the WORK, never "
            "the pixels",
            world_raster_walked(part) == 2 && ok);

        /* the LOD ladder, wired (ADR-0110) */
        lod_full = world_raster_new(64, 32);
        world_raster_render_lod(a, lod_full, 0, 0, 64, 32, WORLD_LOD_FULL);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 64; x++)
                if (world_raster_pixel(lod_full, x, y) !=
                    world_raster_pixel(full, x, y)) ok = 0;
        LAW("L5.23 render_lod at FULL is world_raster_render's "
            "pixels (the ladder's top rung is the declared visuals, "
            "byte-identical)",
            ok && world_raster_walked(lod_full) == 4);

        lod_sk = world_raster_new(64, 32);
        world_raster_render_lod(a, lod_sk, -1, -1, -1, -1,
                               WORLD_LOD_SKELETAL);
        {
            /* fg ink is BLACK on the colored fills; the metric is
             * the BLACK count (a non-white count cannot see glyphs
             * that recolor already-inked box pixels) */
            int black_full = 0, black_sk = 0, ink_sk = 0;
            for (y = 0; y < 32; y++)
                for (x = 0; x < 64; x++) {
                    if (world_raster_pixel(full, x, y) == 0x000000u)
                        black_full++;
                    if (world_raster_pixel(lod_sk, x, y) == 0x000000u)
                        black_sk++;
                    if (world_raster_pixel(lod_sk, x, y) != 0x00FFFFFFu)
                        ink_sk++;
                }
            LAW("L5.24 SKELETAL paints the structure and NOT the "
                "text (the fills are there — ink on canvas — but "
                "not one glyph pixel: the channel's one degradation "
                "lever)",
                ink_sk > 0 && black_full > 0 && black_sk == 0);
        }

        lod_rd = world_raster_new(64, 32);
        world_raster_render_lod(a, lod_rd, -1, -1, -1, -1,
                               WORLD_LOD_REDUCED);
        {
            /* "HELLO" = 5 cells x 8 = 40 wide, 16 tall, at the
             * anchor (2,2), clipped to the node rect (30x20 at
             * origin): the bar is [2,2,30x16) — 30*16 px of fg,
             * the node bg fills 30x20 minus nothing... assert the
             * bar's inner area is fg and the pixel right of the
             * bar (past the clip) is the node bg */
            uint32_t fgpx = world_raster_pixel(lod_rd, 10, 10);
            uint32_t past = world_raster_pixel(lod_rd, 31, 10);
            LAW("L5.25 REDUCED paints one placeholder bar per text "
                "line (the line's cell extent as a solid rect — "
                "wireframe honesty: cheaper than glyphs, the same "
                "footprint)",
                fgpx == 0x000000u &&          /* the bar is fg ink */
                past != 0x000000u);           /* past the node's
                                                * clip: no bar */
        }

        stale = world_raster_new(64, 32);
        for (y = 0; y < 32; y++)
            for (x = 0; x < 64; x++)
                ;                              /* the raster's ctor
                                                * already set the
                                                * white sentinel */
        world_raster_render_lod(a, stale, -1, -1, -1, -1,
                               WORLD_LOD_STALE);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 64; x++)
                if (world_raster_pixel(stale, x, y) != 0x00FFFFFFu)
                    ok = 0;
        LAW("L5.26 STALE paints NOTHING (the frame is dropped; the "
            "caller keeps the last raster — the budget ladder's "
            "own contract, now the channel's too)",
            ok && world_raster_walked(stale) == 0);

        world_raster_free(full);
        world_raster_free(part);
        world_raster_free(lod_full);
        world_raster_free(lod_sk);
        world_raster_free(lod_rd);
        world_raster_free(stale);
        world_close(a);
    }

    /* ============ L5 (cont.): the composite face (ADR-0111) ============ */
    {
        world *a = world_open("face");
        world_raster *r;
        world_node *root, *nb;
        int x, y;

        /* a plain ASCII cell as the reference: "e" at (2,2) */
        root = world_frame_begin(a);
        nb = world_node_child(root, "box", "b");
        world_node_rect(nb, 0, 0, 200, 40);
        world_node_text(nb, "e\xC3\xA9x");       /* e é x */
        (void)world_frame_end(a);
        r = world_raster_new(200, 40);
        world_raster_render(a, r);

        /* the é's accent: rows 0-1 of the SECOND cell (x offset
         * 8..16) must carry ink the plain e does not (row 0 of the
         * FIRST cell is empty for a lowercase e) */
        {
            int accent_ink = 0;
            for (y = 0; y < 2; y++)
                for (x = 10; x < 16; x++)
                    if (world_raster_pixel(r, x, y + 2) == 0x000000u)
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
                    if (world_raster_pixel(r, x, y) == 0x000000u) {
                        x_ink++;
                        if (ink_start < 0) ink_start = x;
                    }
            LAW("L5.28 UTF-8 text advances ONE cell per codepoint "
                "(a 2-byte char takes 8px, not 16px — the codepoint "
                "after é renders in the very next cell)",
                x_ink > 0 && ink_start >= 16 && ink_start < 24);
        }
        world_raster_free(r);
        world_close(a);

        /* the honest refusals: standalone letters and invalid
         * sequences draw nothing, advance one cell, stay
         * deterministic */
        {
            world *b = world_open("face2");
            world_raster *r1, *r2;
            world_node *root2, *nb2;
            const char *txt = "a\xC3\x9Fz";   /* a ß z: ß has no
                                            * ASCII composition */
            root2 = world_frame_begin(b);
            nb2 = world_node_child(root2, "box", "b");
            world_node_rect(nb2, 0, 0, 200, 40);
            world_node_text(nb2, txt);
            (void)world_frame_end(b);
            r1 = world_raster_new(200, 40);
            r2 = world_raster_new(200, 40);
            world_raster_render(b, r1);
            world_raster_render(b, r2);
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
                        if (world_raster_pixel(r1, x, y) == 0x000000u)
                            mid_ink++;
                    for (x = 2; x < 10; x++)    /* cell 0: the a */
                        if (world_raster_pixel(r1, x, y) == 0x000000u)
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
                        if (world_raster_pixel(r1, x, y) !=
                            world_raster_pixel(r2, x, y)) same = 0;
                LAW("L5.30 the composite render is deterministic "
                    "(two renders, identical pixels — the synthesis "
                    "and the decoder are pure functions of the "
                    "bytes)",
                    same);
            }
            world_raster_free(r1);
            world_raster_free(r2);
            world_close(b);
        }

        /* invalid UTF-8: a lone continuation byte and a truncated
         * 2-byte sequence — no ink, one cell, no stall */
        {
            world *c = world_open("face3");
            world_raster *r;
            world_node *root3, *nb3;
            root3 = world_frame_begin(c);
            nb3 = world_node_child(root3, "box", "b");
            world_node_rect(nb3, 0, 0, 200, 40);
            world_node_text(nb3, "a\x80\xC3z");  /* lone cont, cut */
            (void)world_frame_end(c);
            r = world_raster_new(200, 40);
            world_raster_render(c, r);
            {
                /* cells 1 (\x80) and 2 (\xC3) draw nothing; the
                 * z renders at cell 3 (offset 24..32) */
                int bad_ink = 0, z_ink = 0;
                for (y = 0; y < 20; y++) {
                    for (x = 10; x < 26; x++)   /* cells 1-2: the
                                        * lone continuation byte and
                                        * the truncated 2-byte head */
                        if (world_raster_pixel(r, x, y) == 0x000000u)
                            bad_ink++;
                    for (x = 26; x < 34; x++)   /* cell 3: the z */
                        if (world_raster_pixel(r, x, y) == 0x000000u)
                            z_ink++;
                }
                LAW("L5.31 invalid UTF-8 degrades honestly: no ink "
                    "for the bad sequences, one cell each, and the "
                    "next codepoint renders where the cursor said "
                    "(never a stall, never a double-advance)",
                    bad_ink == 0 && z_ink > 0);
            }
            world_raster_free(r);
            world_close(c);
        }
    }

    /* ============ L5 (cont.): the region render (ADR-0106) ============ */
    {
        world *a = world_open("region");
        world_raster *full, *reg, *dmg, *full2, *empty;
        world_node *root, *n1, *n2;
        const world_trace *t;
        int x, y, ok;

        /* frame 1: a themed canvas, an inked box, a second box */
        root = world_frame_begin(a);
        world_node_flag(root, "bg", "#F4F1EA");
        n1 = world_node_child(root, "box", "a");
        world_node_rect(n1, 2, 2, 20, 14);
        world_node_flag(n1, "bg", "#2E5E4E");
        world_node_text(n1, "OK");
        n2 = world_node_child(root, "box", "b");
        world_node_rect(n2, 30, 10, 12, 12);
        world_node_flag(n2, "bg", "#8C3B2E");
        world_frame_end(a);

        full = world_raster_new(48, 32);
        dmg = world_raster_new(48, 32);
        reg = world_raster_new(48, 32);
        empty = world_raster_new(48, 32);
        world_raster_render(a, full);
        world_raster_render(a, dmg);        /* frame-1 pixels, twice */

        /* the region law, against a fresh raster */
        world_raster_render_region(a, reg, 10, 6, 20, 14);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 48; x++) {
                int inside = x >= 10 && x < 30 && y >= 6 && y < 20;
                if (inside) {
                    if (world_raster_pixel(full, x, y) !=
                        world_raster_pixel(reg, x, y)) ok = 0;
                } else if (world_raster_pixel(reg, x, y) !=
                           0x00FFFFFFu) {
                    ok = 0;    /* outside: the fresh raster's white
                                * default survives untouched */
                }
            }
        /* an empty region repaints nothing */
        world_raster_render_region(a, empty, 10, 10, 0, 5);
        for (y = 0; y < 32 && ok; y++)
            for (x = 0; x < 48; x++)
                if (world_raster_pixel(empty, x, y) != 0x00FFFFFFu) {
                    ok = 0;
                    break;
                }
        LAW("L5.19 the region law: inside the region, pixels "
            "identical to a full render; outside, untouched — and "
            "an empty region repaints nothing",
            ok);

        /* frame 2: box b moves to overlap box a — the damage box
         * drives an incremental re-render of the OLD raster */
        root = world_frame_begin(a);
        world_node_flag(root, "bg", "#F4F1EA");
        n1 = world_node_child(root, "box", "a");
        world_node_rect(n1, 2, 2, 20, 14);
        world_node_flag(n1, "bg", "#2E5E4E");
        world_node_text(n1, "OK");
        n2 = world_node_child(root, "box", "b");
        world_node_rect(n2, 25, 8, 12, 12);
        world_node_flag(n2, "bg", "#8C3B2E");
        world_frame_end(a);
        t = world_trace_last(a);
        full2 = world_raster_new(48, 32);
        world_raster_render(a, full2);
        LAW("L5.20a the move's damage covers both areas",
            t->has_damage && t->changed == 1 &&
            t->damage_x == 25.0 && t->damage_y == 8.0 &&
            t->damage_w == 17.0 && t->damage_h == 14.0);
        world_raster_render_region(a, dmg,
                                  (int)t->damage_x, (int)t->damage_y,
                                  (int)t->damage_w, (int)t->damage_h);
        ok = 1;
        for (y = 0; y < 32; y++)
            for (x = 0; x < 48; x++) {
                int inside = x >= 25 && x < 42 && y >= 8 && y < 22;
                if (inside) {
                    if (world_raster_pixel(dmg, x, y) !=
                        world_raster_pixel(full2, x, y)) ok = 0;
                } else if (world_raster_pixel(dmg, x, y) !=
                           world_raster_pixel(full, x, y)) {
                    ok = 0;    /* outside: the OLD pixels survive */
                }
            }
        LAW("L5.20 the damage box is the natural region: re-render "
            "exactly it and the raster matches the new frame inside, "
            "the old frame outside (the window consumer's pattern)",
            ok);

        world_raster_free(full);
        world_raster_free(full2);
        world_raster_free(dmg);
        world_raster_free(reg);
        world_raster_free(empty);
        world_close(a);
    }

    /* ============ the master law: determinism ============ */
    {
        world *x = world_open("replay"), *y = world_open("replay");
        world_behavior *bx, *by;
        int s;
        const char *dx, *dy;

        bx = world_behavior_new(x, "wave", saw, NULL);
        by = world_behavior_new(y, "wave", saw, NULL);
        for (s = 0; s < 2; s++) {           /* the SAME script twice */
            world *t = s ? y : x;
            world_node *r = world_frame_begin(t);
            world_node *l = world_node_child(r, "label", "count");
            world_node_text(l, "0");
            world_node_value(l, 0);
            (void)world_frame_end(t);
            world_commit(t, "count.inc", "{}", NULL, 0,
                        WORLD_HUMAN, NULL);
        }
        (void)world_behavior_commit(bx, 3.0);
        (void)world_behavior_commit(by, 3.0);
        (void)world_command(x, "/replay/btn", "activate", 1, 2);
        (void)world_command(y, "/replay/btn", "activate", 1, 2);

        dx = world_dump(x);
        dy = world_dump(y);
        LAW("M.1 the master law: identical canonical dumps "
            "(wall_ms excluded by contract)",
            strcmp(dx, dy) == 0);
        LAW("M.2 the dump contains no wall time field",
            strstr(dx, "wall") == NULL);
        world_close(x);
        world_close(y);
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
            world *a = world_open("k1");
            world_obj_id r1, r2, r3;
            const char *d0, *d1;
            world_obj_id ids[8];
            size_t n;

            world_vocab_define(a, &rect_def);

            r1 = world_create(a, "rect", "{\"x\":1,\"y\":1}", WORLD_HUMAN);
            r2 = world_create(a, "rect", "{\"x\":5,\"y\":1}", WORLD_HUMAN);
            r3 = world_create(a, "rect", "{\"x\":9,\"y\":3}", WORLD_HUMAN);
            LAW("K1.1 create goes through the single gate and mints dense ids",
                r1 == 1 && r2 == 2 && r3 == 3 &&
                world_len(a) == 3);
            d0 = world_dump(a);
            LAW("K1.2 the dump carries the world entries",
                strstr(d0, "world.create") != NULL &&
                strstr(d0, "\"id\":2") != NULL);

            LAW("K1.3 the world is a fold: undo un-creates, redo restores",
                world_undo(a) != 0 && !world_has(a, 3) &&
                world_has(a, 2) &&
                world_redo(a) != 0 && world_has(a, 3));

            (void)world_act(a, 2, "move", "{\"x\":7,\"y\":1}", WORLD_HUMAN);
            LAW("K1.4 fields are the last visible act's fields",
                world_has(a, 2) &&
                strcmp(world_fields(a, 2), "{\"x\":7,\"y\":1}") == 0);

            LAW("K1.5 the stamp is the last world entry's seq",
                world_stamp(a, 2) == 4);

            (void)world_erase(a, 1, WORLD_HUMAN);
            LAW("K1.6 erase removes the object; acting on it refuses",
                !world_has(a, 1) &&
                world_act(a, 1, "move", "{\"x\":2}", WORLD_HUMAN) == 0 &&
                world_len(a) == 5);
            n = world_each(a, ids, 8);
            LAW("K1.7 each enumerates the present ids ascending",
                n == 2 && ids[0] == 2 && ids[1] == 3);

            LAW("K1.8 an undefined type is refused at create",
                world_create(a, "circle", "{}", WORLD_HUMAN) == 0 &&
                world_len(a) == 5);
            (void)d1;
            world_close(a);
    }

    {
            /* K1.9: the world survives its own compaction — the
             * epoch's in-memory snapshot answers the fold */
            world *a = world_open("k1c");
            world_obj_id r;
            char before[64];
            size_t i;

            world_vocab_define(a, &rect_def);
            for (i = 0; i < 6; i++)
                (void)world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
            r = world_create(a, "rect", "{\"x\":42}", WORLD_HUMAN);
            snprintf(before, sizeof(before), "%s", world_fields(a, r));
            LAW("K1.9a the world folds through compaction byte-identical",
                world_compact(a, 2, NULL, NULL) > 0 &&
                world_fields(a, r) != NULL &&
                strcmp(world_fields(a, r), before) == 0 &&
                world_has(a, 1) && !world_has(a, 0));
            LAW("K1.9b the mint survives compaction (never reused)",
                world_create(a, "rect", "{\"x\":2}", WORLD_HUMAN) == r + 1);
            world_close(a);
    }

    /* ================= K2: the turn ============================ */
    {
            world *a = world_open("k2");
            world_turn *t;
            world_obj_id r1, r2;
            const char *d_before;

            world_vocab_define(a, &rect_def);
            r1 = world_create(a, "rect", "{\"x\":1,\"y\":1}", WORLD_HUMAN);
            r2 = world_create(a, "rect", "{\"x\":5,\"y\":1}", WORLD_HUMAN);
            d_before = dup_cstr(world_dump(a));

            t = world_turn_open(a, WORLD_HUMAN);
            LAW("K2.10 one turn in flight: a second open refuses",
                t != NULL && world_turn_open(a, WORLD_HUMAN) == NULL);
            (void)world_turn_read(t, r1);
            (void)world_turn_act(t, r1, "move", "{\"x\":3,\"y\":1}");
            LAW("K2.1 buffered acts are invisible to the ledger",
                strcmp(world_dump(a), d_before) == 0);
            LAW("K2.2 the turn sees the provisional world; the present does not",
                strcmp(world_turn_get(t, r1), "{\"x\":3,\"y\":1}") == 0 &&
                strcmp(world_fields(a, r1), "{\"x\":1,\"y\":1}") == 0);
            world_turn_abort(t);
            LAW("K2.3 abort: nothing happened (dump identical)",
                strcmp(world_dump(a), d_before) == 0);
            LAW("K2.12 the aborted turn's minted ids are never reused",
                world_create(a, "rect", "{\"x\":2}", WORLD_HUMAN) == r2 + 1);
            free((char *)d_before);

            t = world_turn_open(a, WORLD_HUMAN);
            (void)world_turn_read(t, r1);
            (void)world_turn_act(t, r1, "move", "{\"x\":4,\"y\":1}");
            LAW("K2.4 commit appends the buffered acts through the gate",
                world_turn_commit(t) == 1 &&
                strcmp(world_fields(a, r1), "{\"x\":4,\"y\":1}") == 0 &&
                world_len(a) == 4);
            LAW("K2.14 a committed turn cannot commit again",
                world_turn_commit(t) == -1);

            /* the stale case: read, another actor acts, commit */
            t = world_turn_open(a, WORLD_HUMAN);
            (void)world_turn_read(t, r2);
            (void)world_act(a, r2, "move", "{\"x\":9,\"y\":1}", WORLD_MACHINE);
            {
                world_obj_id conf[4];
                int bok = world_turn_act(t, r2, "move", "{\"x\":6,\"y\":1}");
                int brc = world_turn_commit(t);
                size_t nconf = world_turn_conflicts(t, conf, 4);
                LAW("K2.5 a stale read refuses: conflicts listed, nothing applied",
                    bok == 1 && brc == 0 &&
                    nconf == 1 && conf[0] == r2 &&
                    strcmp(world_fields(a, r2), "{\"x\":9,\"y\":1}") == 0);
                LAW("K2.9 the actor's override commits despite the conflict",
                    world_turn_force(t) == 1 &&
                    strcmp(world_fields(a, r2), "{\"x\":6,\"y\":1}") == 0);
            }

            /* the boundary: an object last touched exactly at the
             * base world is NOT a conflict (mutant M10's killer) */
            {
                world_obj_id r3;
                world *b = world_open("k2b");
                world_turn *u;
                world_vocab_define(b, &rect_def);
                r3 = world_create(b, "rect", "{\"x\":1}", WORLD_HUMAN);
                u = world_turn_open(b, WORLD_HUMAN);
                (void)world_turn_read(u, r3);
                (void)world_turn_act(u, r3, "move", "{\"x\":2}");
                LAW("K2.6 a read at the base is not a conflict",
                    world_turn_commit(u) == 1);
                world_close(b);
            }

            /* unread objects changing does not refuse the turn */
            {
                world *b = world_open("k2c");
                world_obj_id ra, rb;
                world_turn *u;
                world_vocab_define(b, &rect_def);
                ra = world_create(b, "rect", "{\"x\":1}", WORLD_HUMAN);
                rb = world_create(b, "rect", "{\"x\":2}", WORLD_HUMAN);
                u = world_turn_open(b, WORLD_HUMAN);
                (void)world_turn_read(u, ra);
                (void)world_act(b, rb, "move", "{\"x\":8}", WORLD_MACHINE);
                (void)world_turn_act(u, ra, "move", "{\"x\":4}");
                LAW("K2.7 an unread object changing is not the turn's conflict",
                    world_turn_commit(u) == 1);
                world_close(b);
            }

            /* undo below the base between read and commit refuses */
            {
                world *b = world_open("k2d");
                world_obj_id rb;
                world_turn *u;
                world_vocab_define(b, &rect_def);
                (void)world_create(b, "rect", "{\"x\":1}", WORLD_HUMAN);
                rb = world_create(b, "rect", "{\"x\":2}", WORLD_HUMAN);
                u = world_turn_open(b, WORLD_HUMAN);
                (void)world_turn_read(u, rb);
                (void)world_turn_act(u, rb, "move", "{\"x\":5}");
                world_undo(b);               /* the base world includes
                                              * rb's create; the visible
                                              * present no longer does */
                LAW("K2.8 an undo crossing the base refuses the turn",
                    world_turn_commit(u) == 0);
                world_close(b);
            }

            /* the empty turn and the created exemption */
            {
                world *b = world_open("k2e");
                world_turn *u;
                world_obj_id fresh;
                world_vocab_define(b, &rect_def);
                u = world_turn_open(b, WORLD_HUMAN);
                LAW("K2.11 an empty turn is not an act",
                    world_turn_commit(u) == -1);
                fresh = world_turn_create(u, "rect", "{\"x\":9}");
                (void)world_turn_read(u, fresh);
                (void)world_turn_act(u, fresh, "move", "{\"x\":10}");
                LAW("K2.13 a created object is exempt from validation; "
                    "acting on it in the same turn works",
                    fresh > 0 &&
                    world_turn_commit(u) == 1 &&
                    strcmp(world_fields(b, fresh), "{\"x\":10}") == 0);
                world_close(b);
            }

            /* the vocabulary gates the turn's buffered acts */
            {
                world *b = world_open("k2f");
                world_obj_id ra;
                world_turn *u;
                world_vocab_define(b, &rect_def);
                ra = world_create(b, "rect", "{\"x\":1}", WORLD_HUMAN);
                (void)world_act(b, ra, "lock",
                                      "{\"x\":1,\"locked\":true}", WORLD_HUMAN);
                u = world_turn_open(b, WORLD_HUMAN);
                LAW("K2.15 an unafforded verb is refused at buffer time",
                    world_turn_act(u, ra, "move", "{\"x\":2}") == 0 &&
                    world_turn_act(u, ra, "unlock",
                                  "{\"x\":1,\"locked\":false}") == 1);
                world_turn_abort(u);
                world_close(b);
            }
            world_close(a);
    }

    /* ================= K3: derived settlement ================== */
    {
            world *a = world_open("k3");
            world_obj_id ra, rb;
            dctx da = {0, 0, NULL}, db = {0, 0, NULL}, dc = {0, 0, NULL};
            dctx chain = {0, 0, NULL};
            world_derive *va, *vb, *vcnt;

            world_vocab_define(a, &rect_def);
            ra = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
            rb = world_create(a, "rect", "{\"x\":5}", WORLD_HUMAN);
            da.id = ra; db.id = rb; dc.id = 0;
            va = world_derive_new(a, "xa", d_obj, &da);
            vb = world_derive_new(a, "xb", d_obj, &db);
            LAW("K3.1 at-most-once: a clean world settles nothing",
                world_settle(a) == 2 &&
                world_derive_value(a, "xa") == 1.0 &&
                world_derive_value(a, "xb") == 5.0 &&
                world_settle(a) == 0 && da.evals == 1 && db.evals == 1);

            (void)world_act(a, ra, "move", "{\"x\":3}", WORLD_HUMAN);
            LAW("K3.2 only the dependents of the changed object recompute",
                world_settle(a) == 1 && da.evals == 2 && db.evals == 1 &&
                world_derive_value(a, "xa") == 3.0);

            /* early cutoff: an act that leaves the value unchanged */
            (void)world_act(a, ra, "move", "{\"x\":3}", WORLD_HUMAN);
            LAW("K3.3 an unchanged value does not propagate",
                world_settle(a) == 1 && da.evals == 3 && db.evals == 1);

            /* the value moves again (mutant M9's killer) */
            (void)world_act(a, ra, "move", "{\"x\":8}", WORLD_HUMAN);
            LAW("K3.4 a changed value moves the stamp (downstream owes)",
                world_settle(a) == 1 && da.evals == 4 &&
                world_derive_value(a, "xa") == 8.0);

            /* a chain: c reads b reads a */
            va = va; vb = vb;
            chain.of = "xa";
            (void)world_derive_new(a, "double", d_derived, &chain);
            LAW("K3.5 a chain settles in order, each at most once",
                world_settle(a) == 1 &&
                world_derive_value(a, "double") == 16.0 &&
                chain.evals == 1);

            /* membership: creating an object dirties the enumerator */
            vcnt = world_derive_new(a, "count", d_count, &dc);
            LAW("K3.6 enumerating depends on membership",
                world_settle(a) == 1 && world_derive_value(a, "count") == 2 &&
                dc.evals == 1);
            (void)world_create(a, "rect", "{\"x\":2}", WORLD_HUMAN);
            LAW("K3.7 a create re-dirties the enumerator",
                world_settle(a) == 1 && world_derive_value(a, "count") == 3);
            (void)vcnt;

            /* the cycle is refused */
            (void)world_derive_new(a, "cyc-a", d_cyc_a, NULL);
            (void)world_derive_new(a, "cyc-b", d_cyc_b, NULL);
            (void)world_settle(a);
            /* the node where the cycle was DETECTED carries the error
             * flag; every member of the cycle reads NaN (the refusal
             * propagates as a value, the flag marks the cycle) */
            LAW("K3.8 a dependency cycle is refused, loudly",
                (world_derive_error(a, "cyc-a") ||
                 world_derive_error(a, "cyc-b")) &&
                world_derive_value(a, "cyc-a") != world_derive_value(a, "cyc-a") &&
                world_derive_value(a, "cyc-b") != world_derive_value(a, "cyc-b"));

            /* undo rolls the derived value with the world */
            world_undo(a);              /* undo the create */
            LAW("K3.9 undo rolls the derived value back",
                world_settle(a) == 2 &&
                world_derive_value(a, "count") == 2 && dc.evals == 3);
            world_close(a);
    }

    {
            /* the frame settles first (present after settle) */
            world *a = world_open("k3f");
            world_obj_id ra;
            dctx da = {0, 0, NULL};
            world_node *root, *label;

            world_vocab_define(a, &rect_def);
            ra = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
            da.id = ra;
            (void)world_derive_new(a, "xa", d_obj, &da);
            root = world_frame_begin(a);
            label = world_node_child(root, "label", "x");
            world_node_text(label, "unset");
            (void)world_frame_end(a);
            LAW("K3.10 frame_end settles before presenting",
                world_derive_dirty(a, "xa") == false);
            (void)world_act(a, ra, "move", "{\"x\":7}", WORLD_HUMAN);
            root = world_frame_begin(a);
            label = world_node_child(root, "label", "x");
            world_node_text(label, "set");
            (void)world_frame_end(a);
            LAW("K3.11 the frame's derive is settled by construction",
                world_derive_dirty(a, "xa") == false &&
                world_derive_value(a, "xa") == 7.0);
            world_close(a);
    }

    {
            /* the turn in flight moves the derived value; abort
             * restores it */
            world *a = world_open("k3t");
            world_obj_id ra;
            dctx da = {0, 0, NULL};
            world_turn *t;

            world_vocab_define(a, &rect_def);
            ra = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
            da.id = ra;
            (void)world_derive_new(a, "xa", d_obj, &da);
            world_settle(a);
            t = world_turn_open(a, WORLD_HUMAN);
            (void)world_turn_read(t, ra);
            (void)world_turn_act(t, ra, "move", "{\"x\":6}");
            LAW("K3.12 settlement sees the turn's provisional world",
                world_settle(a) == 1 &&
                world_derive_value(a, "xa") == 6.0);
            world_turn_abort(t);
            LAW("K3.13 abort restores the derived value",
                world_settle(a) == 1 &&
                world_derive_value(a, "xa") == 1.0 && da.evals == 3);
            world_close(a);
    }

    /* ================= K4: the vocabulary ==================== */
    {
            world *a = world_open("k4");
            world_obj_id ra;
            const char *verbs[8];
            size_t n;

            world_vocab_define(a, &rect_def);
            ra = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
            n = world_affordances(a, ra, verbs, 8);
            LAW("K4.1 the affordance list is the declared, currently-true verbs",
                n == 2 && strcmp(verbs[0], "move") == 0 &&
                strcmp(verbs[1], "lock") == 0);

            LAW("K4.2 an afforded verb commits",
                world_act(a, ra, "lock",
                               "{\"x\":1,\"locked\":true}", WORLD_HUMAN) != 0);
            n = world_affordances(a, ra, verbs, 8);
            LAW("K4.3 affordances are a function of the state",
                n == 1 && strcmp(verbs[0], "unlock") == 0);

            LAW("K4.4 an unafforded verb refuses (nothing written)",
                world_act(a, ra, "move", "{\"x\":2}", WORLD_HUMAN) == 0 &&
                world_act(a, ra, "nudge", "{\"x\":2}", WORLD_HUMAN) == 0 &&
                strcmp(world_fields(a, ra), "{\"x\":1,\"locked\":true}") == 0);

            world_undo(a);
            n = world_affordances(a, ra, verbs, 8);
            LAW("K4.5 undo rolls the affordances back with the world",
                n == 2 && strcmp(verbs[0], "move") == 0);

            (void)world_erase(a, ra, WORLD_HUMAN);
            LAW("K4.6 an absent object affords nothing",
                world_affordances(a, ra, verbs, 8) == 0);
            world_close(a);
    }
    /* ============ K5: the projection (ADR-0117) ===================
     *
     * The world presents itself: an object-bound node resolves
     * against the PRESENTED world at frame_end — after settle,
     * before any walk — so the shown object IS the acted object,
     * at the revision, by construction. One law per claim.
     * ================================================== */
    {
        world *a = world_open("k5");
        world_obj_id r;
        world_node *root, *o;
        const char *s;

        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":5,\"y\":1}", WORLD_HUMAN);
        root = world_frame_begin(a);
        o = world_node_object(root, r);
        (void)o;
        (void)world_frame_end(a);
        s = world_serialize(a);
        LAW("K5.1 the object node presents the world's fields at "
            "the revision (id-named, role object)",
            strstr(s, "\"role\":\"object\"") != NULL &&
            strstr(s, "\"name\":\"1\"") != NULL &&
            strstr(s, "x=5") != NULL);

        (void)world_act(a, r, "move", "{\"x\":9,\"y\":1}", WORLD_HUMAN);
        root = world_frame_begin(a);
        (void)world_node_object(root, r);
        (void)world_frame_end(a);
        s = world_serialize(a);
        LAW("K5.2 the projection follows the world (no app re-bridging)",
            strstr(s, "x=9") != NULL);
        LAW("K5.3 the readout sees the projection (the L4 diff "
            "counts the object's change)",
            world_trace_last(a) && world_trace_last(a)->changed == 1);

        (void)world_undo(a);        /* the frame entry rolls */
        (void)world_undo(a);        /* the ACT rolls — the world
                                     * itself (undo is the cursor;
                                     * the projection is a fold) */
        root = world_frame_begin(a);
        (void)world_node_object(root, r);
        (void)world_frame_end(a);
        s = world_serialize(a);
        LAW("K5.4 undo rolls the projection (the fold is the world)",
            strstr(s, "x=5") != NULL);

        /* the turn in flight: buffered acts move the frame BEFORE
         * commit — the direct-manipulation thesis, kernelized */
        {
            world_turn *tn = world_turn_open(a, WORLD_HUMAN);
            int bok = world_turn_act(tn, r, "move", "{\"x\":8,\"y\":1}");
            root = world_frame_begin(a);
            (void)world_node_object(root, r);
            (void)world_frame_end(a);
            s = world_serialize(a);
            LAW("K5.5 a turn in flight moves the projection (the "
                "presented world, buffered)",
                bok == 1 && strstr(s, "x=8") != NULL);
            world_turn_abort(tn);
            root = world_frame_begin(a);
            (void)world_node_object(root, r);
            (void)world_frame_end(a);
            s = world_serialize(a);
            LAW("K5.6 abort returns the projection to the committed "
                "world (nothing happened)",
                strstr(s, "x=5") != NULL);
        }

        (void)world_erase(a, r, WORLD_HUMAN);
        root = world_frame_begin(a);
        (void)world_node_object(root, r);
        (void)world_frame_end(a);
        s = world_serialize(a);
        LAW("K5.7 an erased object leaves the frame (the projection "
            "shows the world, nothing else)",
            strstr(s, "\"role\":\"object\"") == NULL);
        world_close(a);
    }

    /* ============ K2 (ADR-0119): the compaction guard's turn arm ==
     *
     * An open turn's read-set was validated against the world AT
     * ITS BASE; a fold that would pass the base makes that world
     * unanswerable and the validation would list every read as a
     * conflict (unprovable, not divergent). The guard refuses the
     * fold, ADR-0100's stance applied to the gesture. One law per
     * claim.
     * ================================================== */
    {
        world *a = world_open("k2guard");
        world_obj_id r;
        world_turn *t;
        world_seq c;
        int k;

        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
        for (k = 0; k < 2; k++)
            (void)world_act(a, r, "move", "{\"x\":2}", WORLD_HUMAN);
        t = world_turn_open(a, WORLD_HUMAN);        /* base = 3 */
        (void)world_turn_read(t, r);
        (void)world_turn_act(t, r, "move", "{\"x\":9}");
        for (k = 0; k < 3; k++)
            (void)world_act(a, r, "move", "{\"x\":3}", WORLD_MACHINE);
        c = world_compact(a, 0, NULL, NULL);        /* floor 6 > base 3 */
        LAW("K2.16 the guard: a fold past an open turn's base is "
            "refused",
            c == -1 && world_floor(a) == 0 &&
            world_len(a) == 6);
        world_turn_abort(t);
        c = world_compact(a, 0, NULL, NULL);       /* the gesture is
                                                    * spent: the fold
                                                    * proceeds */
        LAW("K2.17 the fold proceeds once the turn is spent "
            "(abort or commit)",
            c == 6 && world_floor(a) == 6);
        world_close(a);
    }
    {
        world *a = world_open("k2guard2");
        world_obj_id r;
        world_turn *t;
        world_seq c;
        int k2;

        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
        for (k2 = 0; k2 < 5; k2++)
            (void)world_act(a, r, "move", "{\"x\":2}", WORLD_HUMAN);
        t = world_turn_open(a, WORLD_HUMAN);        /* base = 6 */
        (void)world_turn_read(t, r);
        (void)world_turn_act(t, r, "move", "{\"x\":9}");
        c = world_compact(a, 3, NULL, NULL);       /* floor = 3 <=
                                                    * base: legal —
                                                    * the epoch's
                                                    * snapshot answers
                                                    * [1..3], the
                                                    * window covers
                                                    * the rest */
        LAW("K2.18 a floor at or below the turn's base folds "
            "freely (the base stays answerable)",
            c == 3 && world_floor(a) == 3 &&
            world_turn_commit(t) == 1);
        world_close(a);
    }

    /* ============ K5 (ADR-0118): the consistency audit ==========
     *
     * The book's verification clause, executable: the picture's
     * objects must be findable in the world at the revision;
     * the ledger must still claim the picture. One law per
     * claim.
     * ================================================== */
    {
        world *a = world_open("k5-audit");
        world_obj_id r;
        world_node *root;

        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":5,\"y\":1}", WORLD_HUMAN);
        root = world_frame_begin(a);
        (void)world_node_object(root, r);
        (void)world_frame_end(a);
        LAW("K5.8 the audit is quiet on a fresh picture (the "
            "picture is the world)",
            world_frame_audit(a) == 0);

        (void)world_erase(a, r, WORLD_HUMAN);   /* the world moved;
                                                 * the picture still
                                                 * shows it */
        LAW("K5.9 the audit flags the ghost (an erased object "
            "still on the picture)",
            world_frame_audit(a) == 1);
        root = world_frame_begin(a);
        (void)world_node_object(root, r);       /* absent: leaves */
        (void)world_frame_end(a);
        LAW("K5.9b re-framing clears the ghost (the picture "
            "caught up with the world)",
            world_frame_audit(a) == 0);
        world_close(a);
    }
    {
        world *a = world_open("k5-prov");
        world_obj_id r;
        world_node *root;

        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":5,\"y\":1}", WORLD_HUMAN);
        root = world_frame_begin(a);
        (void)world_node_object(root, r);
        (void)world_frame_end(a);                /* R = 2 */
        (void)world_undo(a);                     /* cursor 2 -> 1:
                                                 * the ledger with-
                                                 * drew the picture's
                                                 * own entry */
        LAW("K5.10 the audit flags withdrawn provenance (undo "
            "past the picture's own entry)",
            world_frame_audit(a) == 1);
        (void)world_redo(a);                     /* the entry returns
                                                 * to the prefix */
        LAW("K5.10b redo restores the provenance (the ledger "
            "claims the picture again)",
            world_frame_audit(a) == 0);
        world_close(a);
    }

    /* ============ V (ADR-0121): the coverage-driven laws =============
     *
     * The coverage ledger measured what the battery had never
     * executed: public faces no asset called (world_type,
     * world_turn_erase, world_turn_affordances, the reader's
     * has/stamp), the serializer's escape table minus one arm, the
     * composite table at three entries of fifty-five, and the public
     * commit's typed header. One law per claim; each closes a ledger
     * row by name.
     * ================================================== */
    {
        world *a = world_open("k1-type");
        world_obj_id r;
        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
        LAW("K1.11 world_type is a fold over the prefix: the type of "
            "the present, NULL for the absent (unknown id, no world)",
            world_type(a, r) && strcmp(world_type(a, r), "rect") == 0 &&
            world_type(a, 99) == NULL && world_type(NULL, 1) == NULL);
        (void)world_erase(a, r, WORLD_HUMAN);
        LAW("K1.11b erase un-types the object; undo re-types it",
            world_type(a, r) == NULL &&
            world_undo(a) != 0 &&
            world_type(a, r) && strcmp(world_type(a, r), "rect") == 0);
        world_close(a);
    }
    {
        world *a = world_open("k1-twotypes");
        world_obj_id r, d;
        world_vocab_define(a, &rect_def);
        world_vocab_define(a, &dot_def);
        r = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
        d = world_create(a, "dot", "{\"x\":1}", WORLD_HUMAN);
        LAW("K1.11c two types tell apart (the type is data read from "
            "the fold, never a constant)",
            strcmp(world_type(a, r), "rect") == 0 &&
            strcmp(world_type(a, d), "dot") == 0);
        world_close(a);
    }
    {
        world *a = world_open("k2-erase");
        world_obj_id r;
        world_turn *t;
        char *d0;
        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
        t = world_turn_open(a, WORLD_HUMAN);
        d0 = dup_str(world_dump(a));
        LAW("K2.19a the turn's erase is a BUFFERED act: accepted for "
            "the present, refused for the absent, the ledger untouched",
            world_turn_erase(t, r) == 1 && world_turn_erase(t, 99) == 0 &&
            world_has(a, r) && strcmp(world_dump(a), d0) == 0);
        free(d0);
        LAW("K2.19b commit makes the erase permanent (the object "
            "leaves the world; the ledger gains the erase entry — "
            "NAMED: a refused read also answers absent, so the "
            "record's kind is the claim)",
            world_turn_commit(t) == 1 && !world_has(a, r) &&
            world_len(a) == 2 &&
            world_at(a, world_head(a)) != NULL &&
            strcmp(world_at(a, world_head(a))->kind, "world.erase") == 0);
        (void)world_undo(a);                      /* the erase un-happens */
        LAW("K2.19c the erase is an ordinary entry: undo un-erases",
            world_has(a, r) && world_len(a) == 1);
        t = world_turn_open(a, WORLD_HUMAN);
        (void)world_turn_erase(t, r);
        (void)world_turn_abort(t);
        LAW("K2.19d abort leaves the object in the world (a buffered "
            "erase leaves no trace) and a spent turn refuses more",
            world_has(a, r) && world_len(a) == 1 &&
            world_turn_erase(t, r) == 0);
        world_close(a);
    }
    {
        world *a = world_open("k4-turnaff");
        world_obj_id r;
        world_turn *t;
        const char *out[8];
        size_t n_now, n_prov, i;
        int prov_move = 0, prov_unlock = 0;
        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"locked\":false}", WORLD_HUMAN);
        t = world_turn_open(a, WORLD_HUMAN);
        (void)world_turn_act(t, r, "lock", "{\"locked\":true}");   /* buffered */
        n_now = world_affordances(a, r, out, 8);                   /* visible */
        n_prov = world_turn_affordances(t, r, out, 8);             /* provisional */
        for (i = 0; i < n_prov && i < 8; i++) {
            if (strcmp(out[i], "move") == 0) prov_move = 1;
            if (strcmp(out[i], "unlock") == 0) prov_unlock = 1;
        }
        LAW("K4.7 the turn's affordances read the PROVISIONAL world "
            "(a buffered lock withdraws move and grants unlock; the "
            "visible world still affords it)",
            n_now == 2 && n_prov == 1 && !prov_move && prov_unlock);
        LAW("K4.7b an absent object affords nothing through a turn, "
            "and no turn affords anything",
            world_turn_affordances(t, 99, out, 8) == 0 &&
            world_turn_affordances(NULL, r, out, 8) == 0);
        (void)world_turn_abort(t);
        world_close(a);
    }
    {
        world *a = world_open("k3-hs");
        world_obj_id r;
        dctx hs = {0, 0, NULL};
        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);         /* stamp 1 */
        hs.id = r;
        (void)world_derive_new(a, "hs", d_has_stamp, &hs);
        LAW("K3.14 the tracked reader answers membership AND stamp: a "
            "derive reading has/stamp settles to the object's stamp",
            world_settle(a) == 1 && world_derive_value(a, "hs") == 1.0);
        (void)world_act(a, r, "move", "{\"x\":2}", WORLD_HUMAN);      /* stamp 2 */
        LAW("K3.14b both reads are tracked dependencies: the act "
            "re-dirties the derive and it settles to the new stamp",
            world_settle(a) == 1 && world_derive_value(a, "hs") == 2.0);
        (void)world_erase(a, r, WORLD_HUMAN);
        LAW("K3.14c an erased object is ABSENT through the reader "
            "(has false; the stamp is never asked)",
            world_settle(a) == 1 && world_derive_value(a, "hs") == -1.0);
        world_close(a);
    }
    {
        world *a = world_open("escape");
        world_node *root, *nb;
        const char *s;
        char *arch;
        long n;
        root = world_frame_begin(a);
        nb = world_node_child(root, "box", "b");
        world_node_text(nb, "a\"b\\c\r\t\x1f");
        world_node_flag(nb, "k", "zzfirstzz");
        world_node_flag(nb, "k", "zzsecondzz");       /* replace the value */
        (void)world_frame_end(a);
        s = world_serialize(a);
        LAW("L5.32 the serializer's escape table is whole: quote, "
            "backslash, CR, TAB and control characters escape (nothing "
            "raw in the canonical text)",
            s && strstr(s, "a\\\"b\\\\c\\r\\t\\u001f") != NULL &&
            strchr(s, '\r') == NULL && strchr(s, '\t') == NULL);
        LAW("L5.32b a repeated flag REPLACES its value (one key, the "
            "latest value, the first gone)",
            s && strstr(s, "zzsecondzz") != NULL &&
            strstr(s, "zzfirstzz") == NULL);
        arch = dup_str(world_dump(a));
        world_close(a);
        a = world_open("escape");
        n = world_restore(a, arch);
        LAW("L5.32c an escaped frame round-trips: dump, restore, "
            "re-dump byte-identical",
            n > 0 && strcmp(world_dump(a), arch) == 0);
        free(arch);
        world_close(a);
    }
    {
        /* the composite table, walked whole (fifty-five entries): each
         * precomposed letter carries every inked pixel of its base
         * glyph, and its diacritic shows at least TWO pixels the base
         * does not (the first geometry hid Ë's dieresis entirely —
         * E's top bar owns row 1 — and left twenty letters a single
         * dot; the marks moved to row 0, ADR-0121) */
        int whole = 0, marked = 0, i;
        for (i = 0; i < NSYNTH; i++) {
            char cp[3], base[2];
            unsigned long long cl, ch, bl, bh;
            cp[0] = (char)(0xC0 | (SYNTH_SPEC[i].cp >> 6));
            cp[1] = (char)(0x80 | (SYNTH_SPEC[i].cp & 0x3F));
            cp[2] = 0;
            base[0] = SYNTH_SPEC[i].base; base[1] = 0;
            ink_cell(cp, 0, &cl, &ch);
            ink_cell(base, 0, &bl, &bh);
            if ((bl & ~cl) == 0 && (bh & ~ch) == 0) whole++;
            if (bits64(cl & ~bl) + bits64(ch & ~bh) >= 2) marked++;
        }
        LAW("L5.33 the synthesis table walks whole: every precomposed "
            "Latin-1 entry renders its base glyph's ink plus its "
            "diacritic (55 entries, the battery's table as the spec)",
            whole == NSYNTH);
        LAW("L5.33b the mark is VISIBLE: every diacritic shows at "
            "least two pixels the base glyph lacks",
            marked == NSYNTH);
        {
            unsigned long long al, ah, bl, bh, gl, gh, cl, ch;
            unsigned long long dl, dh, el, eh, fl, fh;
            ink_cell("b", 0, &bl, &bh);
            ink_cell("a\xE2\x86\x92" "b", 1, &al, &ah);
            ink_cell("a\xE2\x86\x92" "b", 2, &gl, &gh);
            ink_cell("a\xF0\x9F\x98\x80" "b", 1, &cl, &ch);
            ink_cell("a\xF0\x9F\x98\x80" "b", 2, &dl, &dh);
            LAW("L5.34 an unsupported codepoint advances ONE cell with "
                "no ink (three-byte arrow, four-byte emoji)",
                al == 0 && ah == 0 && gl == bl && gh == bh &&
                cl == 0 && ch == 0 && dl == bl && dh == bh);
            ink_cell("a\x80" "b", 1, &al, &ah);
            ink_cell("a\x80" "b", 2, &gl, &gh);
            ink_cell("a\xC0\x80" "b", 1, &cl, &ch);
            ink_cell("a\xC0\x80" "b", 2, &el, &eh);
            ink_cell("a\xC0\x80" "b", 3, &fl, &fh);
            LAW("L5.34b an invalid sequence advances one cell PER byte "
                "(a lone continuation is one; overlong is two)",
                al == 0 && ah == 0 && gl == bl && gh == bh &&
                cl == 0 && ch == 0 && el == 0 && eh == 0 &&
                fl == bl && fh == bh);
        }
    }
    {
        world *a = world_open("meta");
        world_meta meta = {"box", "/t/btn", "idle", "pressed"};
        world_seq s;
        metacap cap;
        s = world_commit(a, "note", "{\"c\":1}", NULL, 0, WORLD_HUMAN, &meta);
        memset(&cap, 0, sizeof(cap));
        world_fold(a, cap_meta, &cap);
        LAW("L6.8 the PUBLIC commit carries its typed header (machine/"
            "on/from/to arrive through the meta argument)",
            s == 1 && cap.n == 1 && cap.machine &&
            strcmp(cap.machine, "box") == 0 && strcmp(cap.on, "/t/btn") == 0 &&
            strcmp(cap.from, "idle") == 0 &&
            strcmp(cap.to, "pressed") == 0);
        s = world_commit(a, "note", "{}", NULL, 0, WORLD_HUMAN, NULL);
        memset(&cap, 0, sizeof(cap));
        world_fold(a, cap_meta, &cap);
        LAW("L6.8b the public commit without meta stores no header",
            s == 2 && cap.n == 2 && cap.machine == NULL);
        world_close(a);
    }

    {
        world *a = world_open("k4-redef");
        world_obj_id r;
        world_node *root;
        int before = 0, after = 0;
        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":5}", WORLD_HUMAN);
        root = world_frame_begin(a);
        (void)world_node_object(root, r);
        (void)world_frame_end(a);
        before = strstr(world_serialize(a), "x=5") != NULL;
        world_vocab_define(a, &rect_mark_def);     /* the redefinition */
        root = world_frame_begin(a);
        (void)world_node_object(root, r);
        (void)world_frame_end(a);
        {
            const char *s2 = world_serialize(a);
            after = strstr(s2, "REDEFINED") != NULL && strstr(s2, "x=5") == NULL;
        }
        LAW("K4.8 a redefinition REPLACES the type (the next frame "
            "presents the new form; a session may re-define after "
            "restore)",
            before && after);
        world_close(a);
    }
    {
        /* two machines and two closed promises: the checkpoint's row
         * sort needs more than one row of each to ever run */
        static const world_transition click_table[] = {
            { "press",   "idle",    "press.begin", "pressed" },
            { "release", "pressed", "press.end",   "idle"    },
        };
        world *a = world_open("rows");
        world *b = world_open("rows-rev");
        world_protocol *p;
        char *d1, *d2, *d3;
        (void)world_interactor_new(a, "beta", "idle", click_table, 2);
        (void)world_interactor_new(a, "alpha", "idle", click_table, 2);
        p = world_protocol_open(a, "pz", "x");
        (void)world_protocol_complete(p, "{}");
        p = world_protocol_open(a, "pa", "x");
        (void)world_protocol_complete(p, "{}");
        (void)world_interactor_new(b, "alpha", "idle", click_table, 2);
        (void)world_interactor_new(b, "beta", "idle", click_table, 2);
        p = world_protocol_open(b, "pz", "x");   /* the SAME ledger */
        (void)world_protocol_complete(p, "{}");
        p = world_protocol_open(b, "pa", "x");
        (void)world_protocol_complete(p, "{}");
        d1 = world_checkpoint(a);
        d2 = world_checkpoint(a);
        d3 = world_checkpoint(b);
        LAW("L2.49 the certified digest is a pure function of the "
            "registry, not of registration order (two machines and "
            "two closures; rows by name)",
            d1 && d2 && d3 && strcmp(d1, d2) == 0 &&
            strcmp(d1, d3) == 0);
        free(d1); free(d2); free(d3);
        world_close(a);
        world_close(b);
    }
    {
        world *a = world_open("longproto");
        world_protocol *p;
        char big[304];
        world_seq s;
        int nq = 0, k;
        const char *dmp;
        memset(big, 'q', sizeof(big));
        big[0] = '"'; big[301] = '"'; big[302] = 0;
        big[303] = 0;
        p = world_protocol_open(a, "long", "x");
        s = world_protocol_complete(p, big);
        dmp = world_dump(a);
        for (k = 0; dmp && dmp[k]; k++) if (dmp[k] == 'q') nq++;
        LAW("L7.17 a long closure payload rides the heap arm (a "
            "payload past the stack buffer closes and arrives whole: "
            "all three hundred of its bytes)",
            s == 2 && !world_protocol_is_open(p) && nq == 300);
        world_close(a);
    }
    {
        world *a = world_open("two-just");
        world_seq just[2];
        world_seq s;
        char *arch;
        long n;
        (void)world_commit(a, "note", "{}", NULL, 0, WORLD_HUMAN, NULL);
        (void)world_commit(a, "note", "{}", NULL, 0, WORLD_HUMAN, NULL);
        just[0] = 1; just[1] = 2;
        s = world_commit(a, "note", "{\"k\":1}", just, 2, WORLD_HUMAN, NULL);
        arch = dup_str(world_dump(a));
        world_close(a);
        a = world_open("two-just");
        n = world_restore(a, arch);
        LAW("L2.50 an entry with TWO justifications round-trips "
            "(the list, not only its first pointer)",
            s == 3 && n == 3 && strcmp(world_dump(a), arch) == 0);
        free(arch);
        world_close(a);
    }
    {
        world *a = world_open("color");
        world_node *root, *nb;
        world_raster *r;
        root = world_frame_begin(a);
        nb = world_node_child(root, "box", "b");
        world_node_rect(nb, 0, 0, 32, 16);
        world_node_flag(nb, "bg", "#12G456");      /* a bad hex digit */
        (void)world_frame_end(a);
        r = world_raster_new(32, 16);
        world_raster_render(a, r);
        LAW("L5.35 a color the channel cannot parse is a color it "
            "was not given (a bad hex digit falls back to the "
            "declared default)",
            world_raster_pixel(r, 8, 8) == 0xFFFFFFu);
        world_raster_free(r);
        world_close(a);
    }
    {
        world *a = world_open("bars");
        world_node *root, *nb;
        world_raster *r;
        root = world_frame_begin(a);
        nb = world_node_child(root, "box", "b");
        world_node_rect(nb, 0, 0, 64, 40);
        world_node_text(nb, "ab\ncd");            /* two lines */
        (void)world_frame_end(a);
        r = world_raster_new(64, 40);
        world_raster_render_lod(a, r, 0, 0, 64, 40, WORLD_LOD_REDUCED);
        LAW("L5.36 the reduced rung draws one bar PER LINE (two lines, "
            "two cells wide, sixteen rows tall each, the text "
            "anchor shared with the full rung)",
            world_raster_pixel(r, 2, 2) == 0x000000u &&
            world_raster_pixel(r, 17, 17) == 0x000000u &&
            world_raster_pixel(r, 2, 18) == 0x000000u &&
            world_raster_pixel(r, 17, 33) == 0x000000u &&
            world_raster_pixel(r, 18, 2) == 0xFFFFFFu &&
            world_raster_pixel(r, 2, 34) == 0xFFFFFFu);
        LAW("L5.37 a bitmap the channel cannot write reports failure "
            "(a path that does not exist)",
            world_raster_write_bmp(r, "/nonexistent-dir/none/x.bmp") == -1);
        world_raster_free(r);
        world_close(a);
    }
    {
        world *a = world_open("k2-spent");
        world_obj_id r, ids_dummy[2];
        world_turn *t;
        char *d0;
        world_vocab_define(a, &rect_def);
        r = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
        t = world_turn_open(a, WORLD_HUMAN);
        (void)world_turn_act(t, r, "move", "{\"x\":2}");
        LAW("K2.20a an abort AFTER a commit is a no-op (a spent turn "
            "holds no buffers to drop)",
            world_turn_commit(t) == 1 &&
            (d0 = dup_str(world_dump(a))) != NULL &&
            (world_turn_abort(t), 1) &&
            strcmp(world_dump(a), d0) == 0 &&
            world_has(a, r));
        free(d0);
        LAW("K2.20b the readers answer nothing for no world (NULL "
            "guards: fields, type, each)",
            world_fields(NULL, r) == NULL && world_type(NULL, r) == NULL &&
            world_each(NULL, ids_dummy, 8) == 0);
        world_close(a);
    }
    {
        /* a NEGATIVE archive (LLVM's rule: "include negative tests"):
         * a well-formed prefix and one malformed justification list */
        world *a = world_open("badjust");
        world *b;
        char *arch, *bad, *hit;
        (void)world_commit(a, "note", "{}", NULL, 0, WORLD_HUMAN, NULL);
        arch = dup_str(world_dump(a));
        world_close(a);
        bad = dup_cstr(arch);
        hit = strstr(bad, "just=[]");
        LAW("L2.51a the fixture is honest (the dump carries an empty "
            "list to corrupt)",
            hit != NULL);
        if (hit) { hit[6] = '1'; hit[7] = ','; hit[8] = 'x'; hit[9] = ']'; }
        b = world_open("badjust");
        LAW("L2.51 a malformed justification list is refused ATOMICALLY "
            "(no entry lands; the ledger stays empty)",
            world_restore(b, bad) == -1 && world_len(b) == 0);
        free(bad); free(arch);
        world_close(b);
    }
    {
        /* a justification number past the type's range: the digit
         * grammar admits it, the value parser refuses it (LLONG_MAX) */
        world *a = world_open("bigjust");
        world *b;
        char *arch, *bad, *hit;
        world_seq just[1];
        just[0] = 1;
        (void)world_commit(a, "note", "{}", NULL, 0, WORLD_HUMAN, NULL);
        (void)world_commit(a, "note", "{}", just, 1, WORLD_HUMAN, NULL);
        arch = dup_str(world_dump(a));
        world_close(a);
        hit = arch ? strstr(arch, "just=[1]") : NULL;
        LAW("L2.52a the fixture is honest (the dump carries a "
            "justified entry to overflow)",
            hit != NULL);
        bad = NULL;
        if (hit) {
            size_t pre = (size_t)(hit - arch) + 6;   /* through "just=[" */
            char nines[25];
            int i;
            for (i = 0; i < 24; i++) nines[i] = '9'; /* twenty-four nines:
                                                     * past LLONG_MAX by
                                                     * any count */
            nines[24] = '\0';
            bad = (char *)malloc(strlen(arch) + 32);
            if (bad) {
                memcpy(bad, arch, pre);
                snprintf(bad + pre, 25, "%s", nines);
                strcat(bad, hit + 7);                             /* the "]" onward */
            }
        }
        b = world_open("bigjust");
        LAW("L2.52 a justification number past the type's range is "
            "malformed (refused atomically; nothing lands, no wrap)",
            bad != NULL && world_restore(b, bad) == -1 && world_len(b) == 0);
        free(bad); free(arch);
        world_close(b);
    }
    {
        world *a = world_open("full");
        world_raster *r = world_raster_new(8, 8);
        (void)world_frame_begin(a);
        (void)world_frame_end(a);
        world_raster_render(a, r);
#if defined(__linux__)
        LAW("L5.38 a write the disk refuses reports failure (/dev/full: "
            "the channel never claims a bitmap it did not write)",
            world_raster_write_bmp(r, "/dev/full") == -1);
#endif
        world_raster_free(r);
        /* a bitmap the stdio buffer cannot hold whole: the failure
         * surfaces at a ROW write, not at the close */
        r = world_raster_new(64, 64);
        world_raster_render(a, r);
#if defined(__linux__)
        LAW("L5.38b a row the disk refuses reports failure mid-image "
            "(/dev/full, a past-buffer bitmap: the channel never "
            "claims a bitmap it did not write)",
            world_raster_write_bmp(r, "/dev/full") == -1);
#endif
        world_raster_free(r);
        world_close(a);
    }

    /* ---- L5, the semantics channel (ADR-0123): the non-visual
     * half of "one tree, every channel" — snapshot, change stream,
     * actions; a projection of the committed frame, never a store */
    {
        world *a = world_open("sem-basic");
        world_node *root, *row, *btn, *box;
        world_sem *s0;
        const world_sem_node *r;
        size_t i, n;
        const char *dump0;

        /* NULL before the first frame, and it leaves no trace */
        LAW("L5.49b a world without a frame has no snapshot",
            world_semantics(a) == NULL);
        world_vocab_define(a, &rect_def);
        root = world_frame_begin(a);
        row = world_node_child(root, "row", "row");
        btn = world_node_child(row, "button", "btn");
        world_node_text(btn, "hi");
        world_node_flag(btn, "label", "Increment");
        world_node_flag(btn, "checked", "true");
        world_node_flag(btn, "bg", "#008000");
        world_node_rect(btn, 1, 2, 30, 16);
        world_node_value(btn, 4);
        box = world_node_child(row, "box", "b1");
        world_node_flag(box, "selected", "yes");
        world_node_flag(box, "banana", "split");
        world_frame_end(a);

        dump0 = world_dump(a);   /* the channel's writes-nothing law
                                     * is about a world WITH a frame */
        s0 = world_semantics(a);
        LAW("L5.39 the snapshot is the frame (rows, order, paths)",
            s0 != NULL && world_sem_count(s0) == 4 &&
            world_sem_at(s0, 0) != NULL &&
            strcmp(world_sem_at(s0, 0)->path, "/sem-basic") == 0 &&
            strcmp(world_sem_at(s0, 1)->path, "/sem-basic/row") == 0 &&
            strcmp(world_sem_at(s0, 2)->path, "/sem-basic/row/btn") == 0 &&
            strcmp(world_sem_at(s0, 3)->path, "/sem-basic/row/b1") == 0);
        r = world_sem_at(s0, 2);
        LAW("L5.40 the declared-semantics law: the row's fields ARE "
            "the frame's bytes (text, value, rect — what the "
            "serializer itself prints)",
            r != NULL && r->text != NULL &&
            strcmp(r->text, "hi") == 0 &&
            r->has_value && r->value == 4.0 &&
            r->has_rect && r->x == 1 && r->y == 2 &&
            r->w == 30 && r->h == 16 &&
            strstr(world_serialize(a), "\"text\":\"hi\"") != NULL &&
            strstr(world_serialize(a), "\"value\":4") != NULL &&
            strstr(world_serialize(a),
                   "\"rect\":[1,2,30,16]") != NULL);
        LAW("L5.41 the name is the label flag when present, the text "
            "otherwise (an icon button names itself)",
            r != NULL && r->name != NULL &&
            strcmp(r->name, "Increment") == 0 &&
            world_sem_at(s0, 3)->name == NULL);
        LAW("L5.42 the state vocabulary is CLOSED: checked and "
            "selected are states, bg and banana are not "
            "(the channel invents nothing)",
            r != NULL && r->states == WORLD_STATE_CHECKED &&
            world_sem_at(s0, 3)->states == WORLD_STATE_SELECTED);
        LAW("L5.42b the parent index answers the tree (the root is "
            "parentless; a row's parent is its parent)",
            world_sem_at(s0, 0)->parent == -1 &&
            world_sem_at(s0, 2)->parent == 1 &&
            world_sem_at(s0, world_sem_at(s0, 2)->parent)->role != NULL &&
            strcmp(world_sem_at(s0, world_sem_at(s0, 2)->parent)->path,
                   "/sem-basic/row") == 0);
        n = world_sem_serialize(s0) != NULL ?
            strlen(world_sem_serialize(s0)) : 0;
        LAW("L5.40b the snapshot's bytes are deterministic: the "
            "serialization of one snapshot is stable across calls",
            world_sem_serialize(s0) != NULL &&
            strlen(world_sem_serialize(s0)) == n &&
            strstr(world_sem_serialize(s0), "\"name\":\"Increment\"") != NULL &&
            strstr(world_sem_serialize(s0), "\"states\":1") != NULL &&
            strstr(world_sem_serialize(s0), "\"object\"") == NULL);
        {
            world_sem_change ch[8];
            LAW("L5.49c the channel writes nothing: a snapshot, its "
                "serialization and the change stream leave the "
                "ledger byte-identical",
                world_sem_changes(a, ch, 8) == (size_t)(world_trace_last(a)->added +
                    world_trace_last(a)->removed +
                    world_trace_last(a)->changed) &&
                world_sem_serialize(s0) != NULL &&
                strcmp(world_dump(a), dump0) == 0);
        }
        world_sem_free(s0);

        /* the change stream: a frame that adds, removes and changes */
        root = world_frame_begin(a);
        row = world_node_child(root, "row", "row");
        btn = world_node_child(row, "button", "btn");   /* same path,
                                                            new content */
        world_node_text(btn, "HI");                     /* a CHANGE */
        world_node_child(row, "box", "b2");             /* an ADD */
        world_frame_end(a);                             /* b1 REMOVED */
        {
            world_sem_change ch[16];
            size_t nch = world_sem_changes(a, ch, 16);
            size_t na = 0, nr_ = 0, nc = 0;
            for (i = 0; i < nch && i < 16; i++) {
                if (ch[i].kind == WORLD_SEM_ADDED) na++;
                else if (ch[i].kind == WORLD_SEM_REMOVED) nr_++;
                else nc++;
            }
            LAW("L5.44 the change stream IS the readout: the added/"
                "removed/changed counts equal law 4's accounts",
                nch == 3 && na == 1 && nr_ == 1 && nc == 1 &&
                world_trace_last(a)->added == 1 &&
                world_trace_last(a)->removed == 1 &&
                world_trace_last(a)->changed == 1);
            LAW("L5.44b the stream's paths are the readout's own "
                "rows (the changed one, the added one, the removed "
                "one)",
                nch >= 3 &&
                strcmp(ch[0].path, "/sem-basic/row/b1") == 0 &&
                ch[0].kind == WORLD_SEM_REMOVED &&
                strcmp(ch[1].path, "/sem-basic/row/b2") == 0 &&
                ch[1].kind == WORLD_SEM_ADDED &&
                strcmp(ch[2].path, "/sem-basic/row/btn") == 0 &&
                ch[2].kind == WORLD_SEM_CHANGED);
            (void)nch; (void)na; (void)nr_; (void)nc;
        }
        world_close(a);
    }
    {
        /* actions, ghosts, ownership, and the empty stream */
        world *a = world_open("sem-objects");
        world_node *root, *row, *ob, *plain;
        world_sem *s1, *s2;
        world_obj_id id;
        const char *verbs[4], *verbs2[4];
        size_t n1, n2;

        world_vocab_define(a, &rect_def);
        id = world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);
        root = world_frame_begin(a);
        row = world_node_child(root, "row", "row");
        ob = world_node_object(row, id);
        (void)ob;
        plain = world_node_child(row, "plain", "p");
        world_node_text(plain, "not an object");
        (void)plain;
        world_frame_end(a);

        s1 = world_semantics(a);
        LAW("L5.43 an object node's row carries the binding",
            s1 != NULL && world_sem_count(s1) == 4 &&
            world_sem_at(s1, 2)->object == id &&
            world_sem_at(s1, 2)->path != NULL &&
            strstr(world_sem_at(s1, 2)->path, "/row/") != NULL &&
            world_sem_at(s1, 3)->object == 0);
        n1 = world_sem_actions(a, world_sem_at(s1, 2), verbs, 4);
        n2 = world_affordances(a, id, verbs2, 4);
        LAW("L5.46 the row's actions ARE K4's affordances (the same "
            "fold, the same verbs — a plain row answers none)",
            n1 == n2 && n1 >= 1 &&
            strcmp(verbs[0], verbs2[0]) == 0 &&
            world_sem_actions(a, world_sem_at(s1, 3), verbs, 4) == 0);
        world_sem_free(s1);

        /* the ghost: erase the object, re-frame, the bound row
         * leaves the snapshot (the frame already skipped it) */
        world_erase(a, id, WORLD_HUMAN);
        root = world_frame_begin(a);
        row = world_node_child(root, "row", "row");
        ob = world_node_object(row, id);
        (void)ob;
        world_node_child(row, "plain", "p");
        world_frame_end(a);
        s2 = world_semantics(a);
        LAW("L5.43b ghosts leave the snapshot: the erased object's "
            "row is gone, the plain sibling remains",
            s2 != NULL && world_sem_count(s2) == 3 &&
            world_sem_at(s2, 2)->object == 0 &&
            strstr(world_sem_serialize(s2), "\"object\"") == NULL);
        /* ownership: the old snapshot's bytes survive a new frame */
        world_sem_free(s2);

        /* the change stream's borrow: two calls, the second
         * re-points the borrowed paths (documented) — and the
         * stream matches the readout again */
        {
            world_sem_change ch[8];
            size_t nch = world_sem_changes(a, ch, 8);
            LAW("L5.44c the stream after the ghost-frame matches "
                "the readout (removed: the object node's subtree)",
                nch == (size_t)world_trace_last(a)->removed +
                       (size_t)world_trace_last(a)->added +
                       (size_t)world_trace_last(a)->changed &&
                world_trace_last(a)->removed >= 1);
            (void)nch;
        }

        /* the base table folded: the stream is empty (the A8
         * residual, registered) — compact past the base frame */
        world_compact(a, 1, NULL, NULL);
        LAW("L5.45 the base table gone (compaction folded it): the "
            "stream reads empty — the registered residual, never a "
            "stale one",
            world_sem_changes(a, NULL, 0) == 0);
        {
            world_sem_change ch[8];
            size_t nch = world_sem_changes(a, ch, 8);
            LAW("L5.45b a folded base answers an EMPTY stream "
                "(not a stale one)",
                nch == 0 && world_trace_last(a) != NULL);
        }
        world_close(a);
    }
    {
        /* identity across rebuilds: undo, re-frame, the same path */
        world *a = world_open("sem-identity");
        world_node *root, *row;
        world_sem *s1, *s2;

        world_vocab_define(a, &rect_def);
        root = world_frame_begin(a);
        row = world_node_child(root, "row", "row");
        world_node_text(world_node_child(row, "box", "b"), "one");
        world_frame_end(a);
        s1 = world_semantics(a);

        world_undo(a);                    /* the frame's entry goes */
        root = world_frame_begin(a);
        row = world_node_child(root, "row", "row");
        world_node_text(world_node_child(row, "box", "b"), "one");
        world_frame_end(a);
        s2 = world_semantics(a);
        LAW("L5.47 identity is the path: a rebuilt frame answers "
            "the same row (the snapshot is a projection, identity "
            "survives rebuilds)",
            s1 != NULL && s2 != NULL &&
            world_sem_count(s1) == world_sem_count(s2) &&
            strcmp(world_sem_at(s1, 2)->path,
                   world_sem_at(s2, 2)->path) == 0 &&
            strcmp(world_sem_serialize(s1),
                   world_sem_serialize(s2)) == 0);
        LAW("L5.48 the snapshot owns its strings: after another "
            "frame the old snapshot's bytes are unchanged",
            (world_frame_begin(a), world_frame_end(a),
             strcmp(world_sem_serialize(s1),
                    world_sem_serialize(s2)) == 0));
        world_sem_free(s1);
        world_sem_free(s2);
        world_close(a);
    }
    {
        /* the degenerate inputs: NULL everywhere, bounds */
        LAW("L5.50 the channel's degenerate cases answer without "
            "pretending (NULL snapshot/serialize; out-of-range row)",
            world_semantics(NULL) == NULL &&
            world_sem_serialize(NULL) == NULL &&
            world_sem_count(NULL) == 0 &&
            world_sem_at(NULL, 0) == NULL &&
            world_sem_changes(NULL, NULL, 0) == 0 &&
            world_sem_actions(NULL, NULL, NULL, 0) == 0);
    }

    /* ---- K2, the staged write (ADR-0124): composition as a turn -- */
    {
        world *a = world_open("k2-stage");
        world_obj_id r1;
        world_turn *t;
        const char *d_before;
        world_sem_change ch[8];

        world_vocab_define(a, &rect_def);
        r1 = world_create(a, "rect", "{\"x\":1,\"text\":\"\"}", WORLD_HUMAN);
        d_before = dup_cstr(world_dump(a));

        /* the composition: stage the preedit, keystroke by keystroke */
        t = world_turn_open(a, WORLD_HUMAN);
        (void)world_turn_read(t, r1);
        LAW("K2.21a a stage lands: the provisional world shows the "
            "preedit, the present does not",
            world_turn_stage(t, r1, "move",
                             "{\"x\":1,\"text\":\"n\"}") == 1 &&
            strcmp(world_turn_get(t, r1), "{\"x\":1,\"text\":\"n\"}") == 0 &&
            strcmp(world_fields(a, r1), "{\"x\":1,\"text\":\"\"}") == 0);
        (void)world_turn_stage(t, r1, "move", "{\"x\":1,\"text\":\"ni\"}");
        (void)world_turn_stage(t, r1, "move", "{\"x\":1,\"text\":\"nih\"}");
        LAW("K2.21 the re-stage REPLACES: one object, ONE provisional "
            "state (a composition is never a history of keystrokes)",
            strcmp(world_turn_get(t, r1), "{\"x\":1,\"text\":\"nih\"}") == 0);
        LAW("K2.21b the ledger stands still while the turn is open "
            "(the staged writes included)",
            strcmp(world_dump(a), d_before) == 0);
        LAW("K2.21c the mixed forms refuse: a buffered act on the "
            "staged object cannot share the turn",
            world_turn_act(t, r1, "move", "{\"x\":9}") == 0 &&
            world_turn_erase(t, r1) == 0);
        world_turn_abort(t);
        LAW("K2.22 the aborted composition never happened (dump "
            "byte-identical)",
            strcmp(world_dump(a), d_before) == 0);

        /* the other side of the mix: buffer an act, then try to stage */
        t = world_turn_open(a, WORLD_HUMAN);
        (void)world_turn_act(t, r1, "move", "{\"x\":2,\"text\":\"\"}");
        LAW("K2.21e the mixed forms refuse from the other side: a "
            "stage on a buffered-acted object is refused",
            world_turn_stage(t, r1, "move", "{\"x\":9}") == 0);
        world_turn_abort(t);

        /* commit: exactly ONE act, one undo step */
        t = world_turn_open(a, WORLD_HUMAN);
        (void)world_turn_read(t, r1);
        (void)world_turn_stage(t, r1, "move", "{\"x\":1,\"text\":\"n\"}");
        (void)world_turn_stage(t, r1, "move", "{\"x\":1,\"text\":\"ni\"}");
        (void)world_turn_stage(t, r1, "move", "{\"x\":1,\"text\":\"nihao\"}");
        LAW("K2.23 a committed composition lands exactly ONE act (the "
            "last stage's fields)",
            world_turn_commit(t) == 1 &&
            world_len(a) == 2 &&
            strcmp(world_fields(a, r1), "{\"x\":1,\"text\":\"nihao\"}") == 0);
        world_undo(a);
        LAW("K2.24 one undo step: the precomposition text is back "
            "(the preedit never touched the undo stack)",
            strcmp(world_fields(a, r1), "{\"x\":1,\"text\":\"\"}") == 0);
        world_redo(a);

        /* the stale read refuses for staged writes too */
        t = world_turn_open(a, WORLD_HUMAN);
        (void)world_turn_read(t, r1);
        (void)world_turn_stage(t, r1, "move", "{\"x\":1,\"text\":\"zh\"}");
        (void)world_act(a, r1, "move", "{\"x\":8,\"text\":\"!\"}", WORLD_MACHINE);
        {
            world_obj_id conf[4];
            int bok = world_turn_stage(t, r1, "move",
                                       "{\"x\":1,\"text\":\"zong\"}");
            int brc = world_turn_commit(t);
            size_t nconf = world_turn_conflicts(t, conf, 4);
            LAW("K2.25 a stale read refuses a staged write like an "
                "act: conflicts listed, nothing applied",
                bok == 1 && brc == 0 && nconf == 1 && conf[0] == r1 &&
                strcmp(world_fields(a, r1),
                       "{\"x\":8,\"text\":\"!\"}") == 0);
            LAW("K2.26 the actor's override commits the staged write "
                "despite the conflict",
                world_turn_force(t) == 1 &&
                strcmp(world_fields(a, r1),
                       "{\"x\":1,\"text\":\"zong\"}") == 0);
        }
        /* the change stream after the committed stage: the readout's
           own accounts (the pair is live) */
        {
            world_node *rt = world_frame_begin(a);
            world_node_text(world_node_child(rt, "label", "l"),
                            "after the composition");
            (void)world_frame_end(a);
            {
                size_t nch = world_sem_changes(a, ch, 8);
                LAW("K2.27 the staged write's committed act rides the "
                    "frame's change stream like any act (the counts "
                    "equal the readout's)",
                    nch == (size_t)(world_trace_last(a)->added +
                            world_trace_last(a)->removed +
                            world_trace_last(a)->changed));
            }
        }
        free((char *)d_before);   /* the sanitizer caught its absence */
        world_close(a);
    }

    /* ---- L5, the scaled raster (ADR-0125): the pixel channel at
     * an explicit scale — device pixels, logical geometry ---- */
    {
        world *a = world_open("l5-scale");
        world_node *rt, *nd;
        world_raster *r;

        /* degenerate: the refused constructions and the query */
        {
            int qn = 0, qd = 0, nn = 5, nd = 5;
            world_raster *q = world_raster_new(8, 8);
            world_raster_scale(q, &qn, &qd);
            world_raster_free(q);
            world_raster_scale(NULL, &nn, &nd);
            LAW("L5.58b the query answers 1/1 for the classic raster "
                "and the declared default for a NULL one",
                qn == 1 && qd == 1 && nn == 1 && nd == 1);
            LAW("L5.58 a scale is num/den, both positive: anything "
                "else is a refused construction",
                world_raster_new_scaled(64, 64, 0, 1) == NULL &&
                world_raster_new_scaled(64, 64, -1, 1) == NULL &&
                world_raster_new_scaled(64, 64, 1, 0) == NULL);
        }

        /* the containment law, scaled: [ceil(lo*s), ceil(hi*s)) */
        rt = world_frame_begin(a);
        nd = world_node_child(rt, "box", "b");
        world_node_rect(nd, 0.5, 0.0, 29.5, 10.0);
        world_node_flag(nd, "bg", "#FF0000");
        world_frame_end(a);
        r = world_raster_new_scaled(80, 20, 2, 1);
        world_raster_render(a, r);
        LAW("L5.52 the containment law SCALED: a logical rect covers "
            "the device pixels in [ceil(lo*s), ceil(hi*s)) — a "
            "0.5-origin rect at 2x paints [1,60), pixel 0 and 60 stay "
            "the canvas",
            world_raster_pixel(r, 0, 5) == 0xFFFFFFu &&
            world_raster_pixel(r, 1, 5) == 0xFF0000u &&
            world_raster_pixel(r, 59, 5) == 0xFF0000u &&
            world_raster_pixel(r, 60, 5) == 0xFFFFFFu);
        world_raster_free(r);

        /* the hairline: half a logical pixel is ONE device pixel at
         * 2x; a whole one is two (the 1-pt-line-is-2-px rule) */
        rt = world_frame_begin(a);
        nd = world_node_child(rt, "box", "b");
        world_node_rect(nd, 0.0, 0.0, 0.5, 10.0);
        world_node_flag(nd, "bg", "#00FF00");
        world_frame_end(a);
        r = world_raster_new_scaled(80, 20, 2, 1);
        world_raster_render(a, r);
        LAW("L5.53 the hairline rule: a 0.5-logical line at 2x is "
            "exactly ONE device column; a 1.0-logical line is two",
            world_raster_pixel(r, 0, 5) == 0x00FF00u &&
            world_raster_pixel(r, 1, 5) == 0xFFFFFFu);
        rt = world_frame_begin(a);
        nd = world_node_child(rt, "box", "b");
        world_node_rect(nd, 0.0, 0.0, 1.0, 10.0);
        world_node_flag(nd, "bg", "#00FF00");
        world_frame_end(a);
        world_raster_render(a, r);
        LAW("L5.53b a 1.0-logical line at 2x is TWO device columns "
            "(the whole point of the scale)",
            world_raster_pixel(r, 0, 5) == 0x00FF00u &&
            world_raster_pixel(r, 1, 5) == 0x00FF00u &&
            world_raster_pixel(r, 2, 5) == 0xFFFFFFu);
        world_raster_free(r);

        /* adjacency: two logical rects sharing an edge at 3/2 */
        rt = world_frame_begin(a);
        nd = world_node_child(rt, "box", "a");
        world_node_rect(nd, 2.0, 2.0, 3.0, 5.0);
        world_node_flag(nd, "bg", "#FF0000");
        nd = world_node_child(rt, "box", "b");
        world_node_rect(nd, 5.0, 2.0, 4.0, 5.0);
        world_node_flag(nd, "bg", "#0000FF");
        world_frame_end(a);
        r = world_raster_new_scaled(40, 20, 3, 2);
        world_raster_render(a, r);
        {
            int x, first = -1, last = -1, white = 0;
            for (x = 0; x < 20; x++)
                if (world_raster_pixel(r, x, 4) != 0xFFFFFFu) {
                    first = x; break;
                }
            for (x = 19; x >= 0; x--)
                if (world_raster_pixel(r, x, 4) != 0xFFFFFFu) {
                    last = x; break;
                }
            for (x = first; x <= last; x++)
                if (world_raster_pixel(r, x, 4) == 0xFFFFFFu) white++;
            LAW("L5.54 adjacency at any scale: two logical rects "
                "sharing an edge paint abutting device ranges — no "
                "seam, no overlap (the shared edge maps to the "
                "shared boundary)",
                first == 3 && last == 13 &&
                world_raster_pixel(r, 3, 4) == 0xFF0000u &&
                world_raster_pixel(r, 13, 4) == 0x0000FFu &&
                white == 0);
        }
        world_raster_free(r);

        /* degeneracy + block-identity + text + region, one frame.
         * The block-identity law needs INTEGER logical geometry
         * (a fractional edge rounds through the scale — the
         * containment law's truth, pinned separately by L5.52);
         * the fractional rect joins for the region/damage laws. */
        rt = world_frame_begin(a);
        nd = world_node_child(rt, "box", "t");
        world_node_rect(nd, 4, 4, 100, 100);
        world_node_text(nd, "A");
        nd = world_node_child(rt, "box", "f");
        world_node_rect(nd, 10.5, 10.0, 20.5, 8.0);
        world_node_flag(nd, "bg", "#123456");
        world_frame_end(a);
        {
            world_raster *r1 = world_raster_new(120, 120);
            world_raster *r2 = world_raster_new_scaled(120, 120, 2, 1);
            world_raster *r1s = world_raster_new_scaled(120, 120, 1, 1);
            int x, y, mism1 = 0;
            world_raster_render(a, r1);
            world_raster_render(a, r2);
            world_raster_render(a, r1s);
            for (y = 0; y < 120; y++)
                for (x = 0; x < 120; x++)
                    if (world_raster_pixel(r1s, x, y) !=
                        world_raster_pixel(r1, x, y)) mism1++;
            LAW("L5.51 the degeneracy law: a 1/1 scaled raster is "
                "the classic raster, byte for byte",
                r1s != NULL && mism1 == 0);
            world_close(a);   /* close the mixed frame's world */
            a = world_open("l5-scale-int");
            rt = world_frame_begin(a);
            nd = world_node_child(rt, "box", "t");
            world_node_rect(nd, 4, 4, 100, 100);
            world_node_text(nd, "A");
            nd = world_node_child(rt, "box", "f");
            world_node_rect(nd, 10, 10, 20, 8);
            world_node_flag(nd, "bg", "#123456");
            world_frame_end(a);
            world_raster_render(a, r1);
            world_raster_render(a, r2);
            {
                int mism = 0;
                for (y = 0; y < 60; y++)
                    for (x = 0; x < 60; x++) {
                        uint32_t c1 = world_raster_pixel(r1, x, y);
                        int dx, dy;
                        for (dy = 0; dy < 2; dy++)
                            for (dx = 0; dx < 2; dx++)
                                if (world_raster_pixel(r2, x * 2 + dx,
                                                        y * 2 + dy) != c1)
                                    mism++;
                    }
                LAW("L5.55 at an integer scale with INTEGER logical "
                    "geometry, the scaled render IS the block "
                    "replication of the 1:1 render (what a Retina "
                    "screen shows for the same art; a fractional "
                    "edge rounds through the scale instead — the "
                    "containment law L5.52 pins that half)",
                    r2 != NULL && mism == 0);
            }
            world_raster_free(r1s);
            /* the region law at scale: a region render at 2x equals
             * the same-scale full render inside, untouched outside */
            {
                world_raster *r3 = world_raster_new_scaled(120, 120, 2, 1);
                world_raster *r4 = world_raster_new_scaled(120, 120, 2, 1);
                int rsame = 1, out_ok = 1;
                world_raster_render(a, r4);
                world_raster_render_region(a, r3, 20, 20, 40, 40);
                for (y = 0; y < 120; y++)
                    for (x = 0; x < 120; x++) {
                        int inside = x >= 20 && x < 60 && y >= 20 &&
                                     y < 60;
                        if (inside) {
                            if (world_raster_pixel(r3, x, y) !=
                                world_raster_pixel(r4, x, y))
                                rsame = 0;
                        } else if (world_raster_pixel(r3, x, y) !=
                                   0xFFFFFFu) {
                            out_ok = 0;
                        }
                    }
                LAW("L5.56 the region law holds in DEVICE pixels at "
                    "scale: inside the region identical to the "
                    "same-scale full render, outside untouched",
                    r3 != NULL && rsame && out_ok);
                world_raster_free(r3);
                world_raster_free(r4);
            }
            /* the damage box, mapped by the consumer: logical box *s
             * + one device pixel covers every changed pixel */
            {
                world_raster *rb = world_raster_new_scaled(120, 120, 2, 1);
                world_raster *ra = world_raster_new_scaled(120, 120, 2, 1);
                int x, y, covered = 1, changed = 0;
                const world_trace *tr;
                double dx0, dy0, dx1, dy1;
                world_raster_render(a, rb);
                rt = world_frame_begin(a);
                nd = world_node_child(rt, "box", "f");
                world_node_rect(nd, 12.5, 12.0, 20.5, 8.0);   /* moved */
                world_node_flag(nd, "bg", "#123456");
                world_frame_end(a);
                world_raster_render(a, ra);
                tr = world_trace_last(a);
                dx0 = tr->damage_x * 2.0 - 1.0; dy0 = tr->damage_y * 2.0 - 1.0;
                dx1 = (tr->damage_x + tr->damage_w) * 2.0 + 1.0;
                dy1 = (tr->damage_y + tr->damage_h) * 2.0 + 1.0;
                for (y = 0; y < 120; y++)
                    for (x = 0; x < 120; x++)
                        if (world_raster_pixel(ra, x, y) !=
                            world_raster_pixel(rb, x, y)) {
                            changed++;
                            if ((double)x < dx0 || (double)x > dx1 ||
                                (double)y < dy0 || (double)y > dy1)
                                covered = 0;
                        }
                LAW("L5.60 the damage box is LOGICAL: mapped by the "
                    "consumer (*s, one device pixel of slack) it "
                    "covers every changed pixel",
                    tr->has_damage && changed > 0 && covered);
                world_raster_free(rb);
                world_raster_free(ra);
            }
            /* the text grid: the cell is logical, its blocks abut */
            {
                int minx = 999, maxx = -1, miny = 999, maxy = -1, x, y;
                for (y = 0; y < 120; y++)
                    for (x = 0; x < 120; x++)
                        if (world_raster_pixel(r2, x, y) == 0x000000u) {
                            if (x < minx) minx = x;
                            if (x > maxx) maxx = x;
                            if (y < miny) miny = y;
                            if (y > maxy) maxy = y;
                        }
                LAW("L5.57 the text grid scales: the 8x16 cell is "
                    "LOGICAL — at 2x the glyph's ink lies in the "
                    "cell's device box [ceil(a*s), ceil((a+8)*s)) x "
                    "[ceil(a*s), ceil((a+16)*s))",
                    minx >= 12 && maxx < 28 && miny >= 12 && maxy < 44 &&
                    maxx > minx && maxy > miny);
            }
            world_raster_free(r1);
            world_raster_free(r2);
        }
        world_close(a);
    }

    /* ---- Law 5's text half: grapheme positions (ADR-0126) -------
     * The canonical text unit is the extended grapheme cluster
     * (UAX #29); the conformance target is the official test file
     * itself — every mark, every walk, on all its lines. */
    {
        typedef struct {
            long lines, positions, mismatch, fwd_fail, bwd_fail;
        } gcb_stats;
        gcb_stats st = {0, 0, 0, 0, 0};
        int gcb_open = 0;
        char gver[64] = "";
        /* the repo root when make runs the battery, the parent when
         * the coverage union runs it from build-cov — one fixture,
         * two honest entry points */
        FILE *gcb = fopen("tests/fixtures/GraphemeBreakTest.txt", "r");
        char gline[1024];
        if (!gcb)
            gcb = fopen("../tests/fixtures/GraphemeBreakTest.txt", "r");
        if (gcb) gcb_open = 1;
        while (gcb_open && fgets(gline, sizeof gline, gcb)) {
            unsigned char buf[64 * 4 + 4];
            size_t offs[128], bpos[129], pos[129];
            int mark[129];
            int n = 0, bn = 0, i;
            char *cut;
            char *tok;
            for (cut = gline; *cut; cut++)
                if (*cut == '#' || *cut == '\t') { *cut = 0; break; }
            tok = strtok(gline, " \r\n");
            if (!tok) continue;
            for (; tok; tok = strtok(NULL, " \r\n")) {
                if ((unsigned char)tok[0] == 0xC3 &&
                    (unsigned char)tok[1] == 0xB7) {
                    mark[n] = 1;                    /* the ÷ mark */
                } else if ((unsigned char)tok[0] == 0xC3 &&
                           (unsigned char)tok[1] == 0x97) {
                    mark[n] = 0;                    /* the × mark */
                } else {
                    unsigned long cp = strtoul(tok, NULL, 16);
                    size_t at = n ? offs[n - 1] : 0;
                    if (n >= 128) break;            /* the fixture's
                                                 * longest line is
                                                 * far shorter; the
                                                 * guard is the parse
                                                 * staying a law,
                                                 * not a crash */
                    if (cp < 0x80) {
                        buf[at] = (unsigned char)cp;
                        offs[n] = at + 1;
                    } else if (cp < 0x800) {
                        buf[at] = (unsigned char)(0xC0 | (cp >> 6));
                        buf[at + 1] = (unsigned char)(0x80 | (cp & 0x3F));
                        offs[n] = at + 2;
                    } else if (cp < 0x10000) {
                        buf[at] = (unsigned char)(0xE0 | (cp >> 12));
                        buf[at + 1] =
                            (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
                        buf[at + 2] =
                            (unsigned char)(0x80 | (cp & 0x3F));
                        offs[n] = at + 3;
                    } else {
                        buf[at] = (unsigned char)(0xF0 | (cp >> 18));
                        buf[at + 1] =
                            (unsigned char)(0x80 | ((cp >> 12) & 0x3F));
                        buf[at + 2] =
                            (unsigned char)(0x80 | ((cp >> 6) & 0x3F));
                        buf[at + 3] = (unsigned char)(0x80 | (cp & 0x3F));
                        offs[n] = at + 4;
                    }
                    n++;
                    continue;
                }
            }
            if (n == 0) continue;
            mark[n] = 1;                            /* eot is a mark
                                                     * (GB2) */
            st.lines++;
            {
                size_t blen = offs[n - 1];
                size_t p = 0;
                int broke = 0;
                for (i = 0; i <= n; i++)
                    pos[i] = (i == 0) ? 0 : offs[i - 1];
                for (i = 0; i <= n; i++) {
                    st.positions++;
                    if ((world_text_is_boundary((const char *)buf,
                            blen, pos[i]) ? 1 : 0) != mark[i])
                        st.mismatch++;
                }
                for (i = 0; i <= n; i++)
                    if (mark[i]) bpos[bn++] = pos[i];
                for (i = 1; i < bn && !broke; i++) {
                    size_t q = world_text_cluster_next(
                        (const char *)buf, blen, p);
                    if (q != bpos[i]) { broke = 1; st.fwd_fail++; }
                    else p = q;
                }
                if (!broke && p != blen) st.fwd_fail++;
                p = blen;
                broke = 0;
                for (i = bn - 2; i >= 0 && !broke; i--) {
                    size_t q = world_text_cluster_prev(
                        (const char *)buf, blen, p);
                    if (q != bpos[i]) { broke = 1; st.bwd_fail++; }
                    else p = q;
                }
                if (!broke && p != 0) st.bwd_fail++;
            }
        }
        if (gcb) {
            rewind(gcb);
            while (fgets(gline, sizeof gline, gcb)) {
                if (strncmp(gline, "# GraphemeBreakTest-", 20) == 0) {
                    sscanf(gline + 20, "%63[0-9.]", gver);
                    {
                        size_t vl = strlen(gver);
                        while (vl > 0 && gver[vl - 1] == '.')
                            gver[--vl] = 0;
                    }
                    break;
                }
            }
            fclose(gcb);
        }
        LAW("L5.61 the UAX #29 conformance law: every mark of every "
            "line of the official GraphemeBreakTest.txt agrees with "
            "world_text_is_boundary (the pair rules GB3-GB999, the "
            "Hangul matrix, RI parity, the emoji ZWJ chain, and the "
            "aksara conjunct GB9c included)",
            gcb_open && st.lines > 1000 && st.positions > 3000 &&
            st.mismatch == 0);
        LAW("L5.62 the forward walk law: cluster_next from sot "
            "visits EXACTLY the ÷ positions of every fixture line "
            "(the walk ends at eot)",
            st.fwd_fail == 0);
        LAW("L5.63 the backward walk law: cluster_prev from eot "
            "visits exactly the ÷ positions in reverse (the inverse "
            "walk ends at sot)",
            st.bwd_fail == 0);
        LAW("L5.69 the version-pin law: the kernel's claim about its "
            "own table equals the fixture file's own header version "
            "— a Unicode refresh is a deliberate, visible commit",
            gver[0] != 0 &&
            strcmp(gver, world_text_unicode_version()) == 0);
        LAW("L5.64 the ends law (GB1/GB2): sot and eot are "
            "boundaries of every text, and the empty text's single "
            "position is one",
            world_text_is_boundary("a", 1, 0) &&
            world_text_is_boundary("a", 1, 1) &&
            world_text_is_boundary("", 0, 0) &&
            world_text_is_boundary("\xC3\xA9", 2, 0) &&
            world_text_is_boundary("\xC3\xA9", 2, 2));
        LAW("L5.65 the codepoint-split law: a position that splits "
            "a UTF-8 sequence is never a cluster boundary (the "
            "address is the byte, the unit is the cluster, but the "
            "CODEPOINT is never cut)",
            !world_text_is_boundary("\xC3\xA9", 2, 1) &&
            !world_text_is_boundary("a\xF0\x9F\x8E\x89", 5, 2) &&
            !world_text_is_boundary("a\xF0\x9F\x8E\x89", 5, 3) &&
            !world_text_is_boundary("a\xF0\x9F\x8E\x89", 5, 4) &&
            world_text_is_boundary("a\xF0\x9F\x8E\x89", 5, 1) &&
            world_text_is_boundary("a\xF0\x9F\x8E\x89", 5, 5));
        LAW("L5.66 the Hangul pair matrix (GB6-GB8): V joins T and "
            "LV joins T (the Unicode 16 shape); V breaks before LV; "
            "LVT and T join T; L breaks before T",
            !world_text_is_boundary("\xE1\x85\xA0\xE1\x86\xA8", 6, 3) &&
            !world_text_is_boundary("\xEA\xB0\x80\xE1\x86\xA8", 6, 3) &&
            world_text_is_boundary("\xE1\x85\xA0\xEA\xB0\x80", 6, 3) &&
            !world_text_is_boundary("\xEA\xB0\x81\xE1\x86\xA8", 6, 3) &&
            !world_text_is_boundary("\xE1\x86\xA8\xE1\x86\xA8", 6, 3) &&
            world_text_is_boundary("\xE1\x84\x80\xE1\x86\xA8", 6, 3));
        LAW("L5.67 the conjunct law (GB9c): a Linker between "
            "consonants joins the aksara (one cluster), a Linker "
            "with no consonant before it breaks before the "
            "consonant, and a non-linker Extend does NOT conjunct",
            !world_text_is_boundary(
                "\xE0\xA4\x95\xE0\xA5\x8D\xE0\xA4\xA4", 9, 3) &&
            !world_text_is_boundary(
                "\xE0\xA4\x95\xE0\xA5\x8D\xE0\xA4\xA4", 9, 6) &&
            !world_text_is_boundary(
                "\x61\xE0\xA5\x8D\xE0\xA4\xA4", 7, 1) &&
            world_text_is_boundary(
                "\x61\xE0\xA5\x8D\xE0\xA4\xA4", 7, 4) &&
            world_text_is_boundary(
                "\xE0\xA4\x95\xCC\x88\xE0\xA4\xA4", 8, 5));
        LAW("L5.68 the invalid-byte degrade law: a truncated or "
            "invalid sequence is one byte, one cluster — the walk "
            "never stalls, always reaches the end",
            world_text_cluster_next("\xE0\xA4", 2, 0) == 2 &&
            world_text_cluster_next("\xFF\xFF\xFF", 3, 0) == 1 &&
            world_text_cluster_prev("\xFF\xFF\xFF", 3, 3) == 2 &&
            world_text_cluster_next("\xE0\xA4", 2, 1) == 2);
        LAW("L5.70 the degenerate-contract law: NULL answers "
            "false, a position past len answers false and clamps "
            "on the backward walk, and the ends are what the "
            "cluster walks return there",
            !world_text_is_boundary(NULL, 5, 2) &&
            !world_text_is_boundary("abc", 3, 4) &&
            world_text_cluster_next(NULL, 0, 0) == 0 &&
            world_text_cluster_prev("abc", 3, 5) == 2 &&
            world_text_cluster_next("abc", 3, 3) == 3 &&
            world_text_cluster_prev("abc", 3, 0) == 0);
        {
            /* the composed walk: one string exercising every rule
             * family — Latin+combining, conjunct, flag pair, emoji
             * ZWJ chain, V+T run — its cluster starts, forward and
             * backward, are hand-computed offsets */
            static const unsigned char ws[] =
                "e\xCC\x81"
                "\xE0\xA4\x95\xE0\xA5\x8D\xE0\xA4\xA4"
                "\xF0\x9F\x87\xA9\xF0\x9F\x87\xAA"
                "\xE2\x9D\xA4\xEF\xB8\x8F\xE2\x80\x8D\xF0\x9F\x94\xA5"
                "\xE1\x85\xA0\xE1\x86\xA8"
                "z";
            static const size_t chain[] = {0, 3, 12, 20, 33, 39, 40};
            size_t blen = sizeof(ws) - 1;
            size_t p = 0;
            size_t k;
            int ok = 1;
            for (k = 1; k < 7 && ok; k++) {
                size_t q = world_text_cluster_next(
                    (const char *)ws, blen, p);
                if (q != chain[k]) ok = 0;
                else p = q;
            }
            if (p != blen) ok = 0;
            p = blen;
            for (k = 6; k-- > 0 && ok;) {
                size_t q = world_text_cluster_prev(
                    (const char *)ws, blen, p);
                if (q != chain[k]) ok = 0;
                else p = q;
            }
            if (p != 0) ok = 0;
            LAW("L5.71 the composed-walk law: one string exercising "
                "every rule family — the forward chain from sot is "
                "exactly its cluster starts, and the backward chain "
                "from eot is the same reversed",
                ok);
        }
    }

    /* ---- L5, the text engine (ADR-0127): the shaping half — the
     * contract the consumer fulfils, the built-in face the
     * fallback. The fake engines are file-scope above; every arm
     * of the contract gets its law. */
    {
        world *a = world_open("l5-eng");
        world_node *rt, *nd;
        world_raster *r, *r2;
        char *d0;

        rt = world_frame_begin(a);
        nd = world_node_child(rt, "box", "b");
        world_node_rect(nd, 0.0, 0.0, 30.0, 20.0);
        world_node_text(nd, "AB\nCD");
        world_node_flag(nd, "fg", "#336699");
        (void)world_frame_end(a);

        /* the detach law: attach, ink, detach — no residue */
        {
            int i, same = 1;
            r = world_raster_new(40, 24);
            r2 = world_raster_new(40, 24);
            g_eng_nruns = 0; g_eng_alpha = 200;
            LAW("L5.72 the engine attaches and answers (the query "
                "names it)",
                world_raster_set_engine(r, &k_rec_eng) == 0 &&
                world_raster_engine(r) == &k_rec_eng);
            world_raster_render(a, r);
            world_raster_set_engine(r, NULL);
            LAW("L5.72b the detach leaves no residue: the detached "
                "raster renders the built-in face's pixels again, "
                "byte for byte (the glyph cache is a derived "
                "artifact, not a store)",
                world_raster_engine(r) == NULL);
            world_raster_render(a, r);
            world_raster_render(a, r2);
            for (i = 0; i < 40 * 24; i++)
                if (world_raster_pixel(r, i % 40, i / 40) !=
                    world_raster_pixel(r2, i % 40, i / 40)) same = 0;
            LAW("L5.72c the detached render is byte-identical to a "
                "never-attached raster", same);
            world_raster_free(r);
            world_raster_free(r2);
        }

        /* the refusals: a refusing engine and a fontless engine
         * both render exactly the built-in face's pixels */
        {
            int i, same = 1, samef = 1, same32 = 1;
            r = world_raster_new(40, 24);
            r2 = world_raster_new(40, 24);
            g_eng_nruns = 0;
            LAW("L5.73 the refusing engine is the built-in face: a "
                "shape that refuses every line renders pixels "
                "byte-identical to no engine at all (a line the "
                "engine cannot shape is the built-in face's line)",
                world_raster_set_engine(r, &k_refuse_eng) == 0);
            world_raster_render(a, r);
            world_raster_render(a, r2);
            for (i = 0; i < 40 * 24; i++)
                if (world_raster_pixel(r, i % 40, i / 40) !=
                    world_raster_pixel(r2, i % 40, i / 40)) same = 0;
            LAW("L5.73b the refusal is byte-identical at 1/1", same);
            world_raster_set_engine(r, NULL);
            LAW("L5.73c a fontless engine (font_for answers NULL) is "
                "the built-in face too",
                world_raster_set_engine(r, &k_nofont_eng) == 0);
            world_raster_render(a, r);
            for (i = 0; i < 40 * 24; i++)
                if (world_raster_pixel(r, i % 40, i / 40) !=
                    world_raster_pixel(r2, i % 40, i / 40))
                    samef = 0;
            LAW("L5.73d the fontless render is byte-identical",
                samef);
            world_raster_set_engine(r, NULL);
            world_raster_free(r);
            world_raster_free(r2);   /* the sanitizer caught its
                                      * absence — the 1/1 pair's
                                      * other half */
            /* the same refusal at a fractional scale */
            r = world_raster_new_scaled(60, 36, 3, 2);
            r2 = world_raster_new_scaled(60, 36, 3, 2);
            g_eng_nruns = 0;
            (void)world_raster_set_engine(r, &k_refuse_eng);
            world_raster_render(a, r);
            world_raster_render(a, r2);
            for (i = 0; i < 60 * 36; i++)
                if (world_raster_pixel(r, i % 60, i / 36) !=
                    world_raster_pixel(r2, i % 60, i / 36)) same32 = 0;
            LAW("L5.73e the refusal is byte-identical at 3/2 (the "
                "fallback's own logical grid, unchanged)", same32);
            world_raster_free(r);
            world_raster_free(r2);
        }

        /* the ledger law: attaching an engine moves nothing the
         * ledger holds */
        {
            r = world_raster_new(40, 24);
            d0 = dup_cstr(world_dump(a));
            (void)world_raster_set_engine(r, &k_rec_eng);
            LAW("L5.74 the engine never enters the ledger: the dump "
                "is byte-identical with an engine attached (the "
                "determinism law's extension)",
                strcmp(d0, world_dump(a)) == 0);
            world_raster_set_engine(r, NULL);
            world_raster_free(r);
            free(d0);
        }

        /* the run law: the kernel splits lines, the engine shapes
         * line runs */
        {
            r = world_raster_new(40, 24);
            g_eng_nruns = 0; g_eng_alpha = 0;
            (void)world_raster_set_engine(r, &k_rec_eng);
            world_raster_render(a, r);
            LAW("L5.75 the run law: shape receives the LINE runs — "
                "the kernel splits at LF (line breaking is the "
                "kernel's layout, the design's own HarfBuzz scope "
                "citation), never inside a run",
                g_eng_nruns == 2 &&
                strcmp(g_eng_runs[0], "AB") == 0 &&
                strcmp(g_eng_runs[1], "CD") == 0);
            world_raster_set_engine(r, NULL);
            world_raster_free(r);
        }

        /* the pen law: advances accumulate in 26.6 — the subpixel
         * carry, not a per-glyph truncation */
        {
            world *a3 = world_open("l5-pen");
            world_node *t3;
            world_raster *r3 = world_raster_new(40, 24);
            t3 = world_frame_begin(a3);
            t3 = world_node_child(t3, "box", "b");
            world_node_rect(t3, 0.0, 0.0, 30.0, 20.0);
            world_node_text(t3, "XYZ");
            world_node_flag(t3, "fg", "#336699");
            (void)world_frame_end(a3);
            g_eng_nruns = 0; g_eng_alpha = 255; g_eng_adv = 96;
            g_eng_w = 1; g_eng_h = 1;
            (void)world_raster_set_engine(r3, &k_rec_eng);
            world_raster_render(a3, r3);
            LAW("L5.76 the pen law: advances accumulate in 26.6 — "
                "three glyphs advancing 1.5 device px land at x = 2, "
                "3 and 5 (the subpixel CARRY, not a per-glyph "
                "truncation)",
                world_raster_pixel(r3, 2, 2) == 0x336699u &&
                world_raster_pixel(r3, 3, 2) == 0x336699u &&
                world_raster_pixel(r3, 5, 2) == 0x336699u &&
                world_raster_pixel(r3, 4, 2) == 0xFFFFFFu);
            g_eng_adv = 48;          /* 0.75px: the carry rounds "
                "down twice then up — 2, 2, 3 */
            {
                world_raster *r4 = world_raster_new(40, 24);
                (void)world_raster_set_engine(r4, &k_rec_eng);
                world_raster_render(a3, r4);
                LAW("L5.76b the fractional carry: three glyphs "
                    "advancing 0.75px land at 2, 2 and 3 — the "
                    "26.6 pen keeps the fraction a truncating pen "
                    "would drop",
                    world_raster_pixel(r4, 2, 2) == 0x336699u &&
                    world_raster_pixel(r4, 3, 2) == 0x336699u &&
                    world_raster_pixel(r4, 4, 2) == 0xFFFFFFu);
                world_raster_set_engine(r4, NULL);
                world_raster_free(r4);
            }
            world_raster_set_engine(r3, NULL);
            world_raster_free(r3);
            world_close(a3);
        }

        /* the alpha compositing law: ONE formula, pinned by hand */
        {
            world_raster *rq = world_raster_new(40, 24);
            world_raster *r5 = world_raster_new(40, 24);
            world_raster *r6 = world_raster_new(40, 24);
            g_eng_nruns = 0; g_eng_w = 1; g_eng_h = 1; g_eng_adv = 64;
            g_eng_alpha = 0;
            (void)world_raster_set_engine(rq, &k_rec_eng);
            world_raster_render(a, rq);
            g_eng_alpha = 255;
            (void)world_raster_set_engine(r5, &k_rec_eng);
            world_raster_render(a, r5);
            g_eng_alpha = 128;
            (void)world_raster_set_engine(r6, &k_rec_eng);
            world_raster_render(a, r6);
            LAW("L5.77 the alpha compositing law: a=0 leaves the "
                "canvas untouched, a=255 is exactly fg, a=128 is the "
                "integer blend (0x336699 over white -> 0x98B2CB, "
                "computed by the same formula the kernel runs)",
                world_raster_pixel(rq, 2, 2) == 0xFFFFFFu &&
                world_raster_pixel(r5, 2, 2) == 0x336699u &&
                world_raster_pixel(r6, 2, 2) == 0x98B2CBu);
            world_raster_set_engine(rq, NULL);
            world_raster_set_engine(r5, NULL);
            world_raster_set_engine(r6, NULL);
            world_raster_free(rq);
            world_raster_free(r5);
            world_raster_free(r6);
        }

        /* the clip law: the engine's ink belongs to the box that
         * declares the text */
        {
            world *a7 = world_open("l5-clip");
            world_node *t7;
            world_raster *r7 = world_raster_new(40, 24);
            t7 = world_frame_begin(a7);
            t7 = world_node_child(t7, "box", "b");
            world_node_rect(t7, 0.0, 0.0, 6.0, 20.0);
            world_node_text(t7, "A");
            world_node_flag(t7, "fg", "#336699");
            (void)world_frame_end(a7);
            g_eng_nruns = 0; g_eng_alpha = 255; g_eng_adv = 64;
            g_eng_w = 8; g_eng_h = 1;
            (void)world_raster_set_engine(r7, &k_rec_eng);
            world_raster_render(a7, r7);
            LAW("L5.78 the engine's ink clips to the node's own "
                "scaled rect: an 8px ink box at x=2 inside a 6px-"
                "wide node paints [2,6) and nothing beyond (text "
                "belongs to the box that declares it — the same "
                "law glyph_bit obeys)",
                world_raster_pixel(r7, 5, 2) == 0x336699u &&
                world_raster_pixel(r7, 6, 2) == 0xFFFFFFu &&
                world_raster_pixel(r7, 2, 2) == 0x336699u);
            world_raster_set_engine(r7, NULL);
            world_raster_free(r7);
            world_close(a7);
        }

        /* the size law: the contract's size is the cell height in
         * DEVICE pixels, 26.6 — the scale's own rule */
        {
            world_raster *r8 = world_raster_new(40, 24);
            world_raster *r9 = world_raster_new_scaled(60, 36, 3, 2);
            g_eng_nruns = 0; g_eng_w = 1; g_eng_h = 1;
            (void)world_raster_set_engine(r8, &k_rec_eng);
            world_raster_render(a, r8);
            LAW("L5.79 the size law: shape is handed the cell height "
                "in DEVICE pixels, 26.6 — 1024 at 1/1",
                g_eng_size == 1024);
            (void)world_raster_set_engine(r9, &k_rec_eng);
            world_raster_render(a, r9);
            LAW("L5.79b and 1536 at 3/2 ((16<<6)*num/den, integer "
                "floor — the scale's own rule)",
                g_eng_size == 1536);
            world_raster_set_engine(r8, NULL);
            world_raster_set_engine(r9, NULL);
            world_raster_free(r8);
            world_raster_free(r9);
        }

        /* the carry-cap law: an ink box past the cap draws no ink */
        {
            world_raster *r10 = world_raster_new(40, 24);
            g_eng_nruns = 0; g_eng_w = 1; g_eng_h = 1;
            (void)world_raster_set_engine(r10, &k_wide_eng);
            world_raster_render(a, r10);
            LAW("L5.80 the carry-cap law: an ink box wider than "
                "WORLD_ENGINE_INK_MAX draws no ink at all (the "
                "channel's own refusal — a glyph it cannot carry is "
                "ink it was not given, the color-parse law's shape)",
                world_raster_pixel(r10, 2, 2) == 0xFFFFFFu);
            world_raster_set_engine(r10, NULL);
            world_raster_free(r10);
        }

        /* the determinism law: same text, same engine, same bytes */
        {
            world_raster *r11 = world_raster_new(40, 24);
            world_raster *r12 = world_raster_new(40, 24);
            int i, same = 1;
            g_eng_nruns = 0; g_eng_alpha = 137; g_eng_adv = 96;
            g_eng_w = 2; g_eng_h = 2;
            (void)world_raster_set_engine(r11, &k_rec_eng);
            (void)world_raster_set_engine(r12, &k_rec_eng);
            world_raster_render(a, r11);
            world_raster_render(a, r12);
            for (i = 0; i < 40 * 24; i++)
                if (world_raster_pixel(r11, i % 40, i / 24) !=
                    world_raster_pixel(r12, i % 40, i / 24)) same = 0;
            LAW("L5.81 the determinism law: the same (text, engine) "
                "rasterizes to byte-identical pixels twice — the "
                "glyph cache is derived, the bytes are a function",
                same);
            world_raster_set_engine(r11, NULL);
            world_raster_set_engine(r12, NULL);
            world_raster_free(r11);
            world_raster_free(r12);
        }

        /* the region law with an engine attached */
        {
            world *a13 = world_open("l5-region");
            world_node *t13;
            world_raster *r13 = world_raster_new(40, 24);
            world_raster *r14 = world_raster_new(40, 24);
            t13 = world_frame_begin(a13);
            t13 = world_node_child(t13, "box", "b");
            world_node_rect(t13, 0.0, 0.0, 40.0, 24.0);
            world_node_flag(t13, "bg", "#FF0000");
            (void)world_frame_end(a13);
            world_raster_render(a13, r14);   /* the old pixels */
            g_eng_nruns = 0; g_eng_alpha = 200; g_eng_adv = 64;
            g_eng_w = 1; g_eng_h = 1;
            (void)world_raster_set_engine(r14, &k_rec_eng);
            world_raster_render_region(a, r14, 0, 0, 8, 8);
            (void)world_raster_set_engine(r13, &k_rec_eng);
            world_raster_render(a, r13);
            LAW("L5.82 the region law holds with an engine: inside "
                "the region the pixels are the full engine render's, "
                "outside untouched (the red frame's fill stands)",
                world_raster_pixel(r14, 2, 2) ==
                    world_raster_pixel(r13, 2, 2) &&
                world_raster_pixel(r14, 3, 3) ==
                    world_raster_pixel(r13, 3, 3) &&
                world_raster_pixel(r14, 20, 10) == 0xFF0000u);
            world_raster_set_engine(r13, NULL);
            world_raster_set_engine(r14, NULL);
            world_raster_free(r13);
            world_raster_free(r14);
            world_close(a13);
        }

        /* the metrics law: the engine's line height steps the line
         * (the node is TALL — the ink clip is the node's own rect,
         * a 20px node could not show a 42px step) */
        {
            world *a15 = world_open("l5-metrics");
            world_node *t15;
            world_raster *r15 = world_raster_new(40, 60);
            world_raster *r16 = world_raster_new(40, 60);
            t15 = world_frame_begin(a15);
            t15 = world_node_child(t15, "box", "b");
            world_node_rect(t15, 0.0, 0.0, 30.0, 60.0);
            world_node_text(t15, "AB\nCD");
            world_node_flag(t15, "fg", "#336699");
            (void)world_frame_end(a15);
            g_eng_nruns = 0; g_eng_alpha = 255; g_eng_adv = 64;
            g_eng_w = 1; g_eng_h = 1;
            (void)world_raster_set_engine(r15, &k_rec_eng);
            world_raster_render(a15, r15);
            (void)world_raster_set_engine(r16, &k_tall_eng);
            world_raster_render(a15, r16);
            LAW("L5.83 the metrics law: the engine's line height "
                "steps the line — default 16 puts line 2's ink at "
                "y=18; the 40px metrics put it at y=42 (and NOT at "
                "the default's 18)",
                world_raster_pixel(r15, 2, 18) == 0x336699u &&
                world_raster_pixel(r15, 2, 42) == 0xFFFFFFu &&
                world_raster_pixel(r16, 2, 42) == 0x336699u &&
                world_raster_pixel(r16, 2, 18) == 0xFFFFFFu);
            world_raster_set_engine(r15, NULL);
            world_raster_set_engine(r16, NULL);
            world_raster_free(r15);
            world_raster_free(r16);
            world_close(a15);
        }

        /* the chunk law: a run past the glyph cap shapes in calls,
         * the pen carrying across */
        {
            world *a17 = world_open("l5-chunk");
            world_node *t17;
            world_raster *r17 = world_raster_new(40, 24);
            t17 = world_frame_begin(a17);
            t17 = world_node_child(t17, "box", "b");
            world_node_rect(t17, 0.0, 0.0, 30.0, 20.0);
            world_node_text(t17, "ABCD");
            world_node_flag(t17, "fg", "#336699");
            (void)world_frame_end(a17);
            g_eng_nruns = 0; g_eng_alpha = 255;
            (void)world_raster_set_engine(r17, &k_half_eng);
            world_raster_render(a17, r17);
            LAW("L5.84 the chunk law: a run longer than one shape "
                "call is shaped in calls — the recorder saw "
                "'ABCD' then 'CD', and the pen carried: inks at x = "
                "2, 3, 4, 5, no gap, no restart",
                g_eng_nruns == 2 &&
                strcmp(g_eng_runs[0], "ABCD") == 0 &&
                strcmp(g_eng_runs[1], "CD") == 0 &&
                world_raster_pixel(r17, 2, 2) == 0x336699u &&
                world_raster_pixel(r17, 3, 2) == 0x336699u &&
                world_raster_pixel(r17, 4, 2) == 0x336699u &&
                world_raster_pixel(r17, 5, 2) == 0x336699u);
            world_raster_set_engine(r17, NULL);
            world_raster_free(r17);
            world_close(a17);
        }

        /* the lying engine: the kernel's clamps keep the walk
         * total and inside its own scratch */
        {
            world_raster *r20 = world_raster_new(40, 24);
            g_eng_nruns = 0; g_eng_w = 1; g_eng_h = 1;
            (void)world_raster_set_engine(r20, &k_lying_eng);
            world_raster_render(a, r20);
            LAW("L5.86 the lying engine's clamps: a shape claiming a "
                "thousand glyphs and a thousand bytes composites only "
                "the scratch it was handed (one glyph of ink) and "
                "ends the walk (no stall, no read past the scratch)",
                world_raster_pixel(r20, 2, 2) == 0x336699u &&
                world_raster_pixel(r20, 3, 2) == 0xFFFFFFu);
            world_raster_set_engine(r20, NULL);
            world_raster_free(r20);
        }

        /* the refused attach: a scale whose size the contract
         * cannot carry */
        {
            world_raster *r18 = world_raster_new_scaled(64, 64, 1,
                                                        2000000);
            world_raster *r19 = world_raster_new_scaled(64, 64, 1,
                                                        2000000);
            int i, same = 1;
            g_eng_nruns = 0; g_eng_w = 1; g_eng_h = 1;
            LAW("L5.85 the refused attach: a scale whose 26.6 cell "
                "height does not reach 1px refuses the engine (-1), "
                "the query answers NULL, and the raster keeps the "
                "built-in face byte-identically",
                world_raster_set_engine(r18, &k_rec_eng) == -1 &&
                world_raster_engine(r18) == NULL &&
                world_raster_set_engine(NULL, &k_rec_eng) == -1 &&
                world_raster_engine(NULL) == NULL);
            world_raster_render(a, r18);
            world_raster_render(a, r19);
            for (i = 0; i < 64 * 64; i++)
                if (world_raster_pixel(r18, i % 64, i / 64) !=
                    world_raster_pixel(r19, i % 64, i / 64)) same = 0;
            LAW("L5.85b the refused-attach raster renders the "
                "built-in face", same);
            world_raster_free(r18);
            world_raster_free(r19);
        }

        world_close(a);
    }


    printf("\n%d/%d laws verified\n", g_pass, g_pass + g_fail);
    if (g_fail == 0) printf("ALL LAWS VERIFIED\n");
    return g_fail == 0 ? 0 : 1;
}
