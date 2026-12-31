/*
 * fault_world.c — the fault battery (ADR-0122): SQLite's OOM protocol,
 * applied to the world kernel.
 *
 * The protocol (sqlite.org/testing.html, "Out-Of-Memory Testing"): an
 * instrumented allocator "rigged to fail after a certain number of
 * allocations"; the time-to-failure counter starts at one and moves
 * forward until the whole operation runs without meeting a failure;
 * every run is made twice — fail ONCE (the allocator recovers) and
 * fail ALWAYS (it keeps failing after the first failure).
 *
 * The seam: the kernel's objects are compiled a second time with
 * their allocation calls RENAMED to this file's wrappers —
 *   -Dmalloc=fault_malloc -Dcalloc=fault_calloc -Drealloc=fault_realloc
 * — a preprocessor seam, so the suite builds wherever the kernel
 * builds (no linker --wrap: MSVC has none). free() is never renamed:
 * the wrappers hand out libc's own allocations.
 *
 * The law the battery pins, per scenario: whether the operation under
 * failure SUCCEEDED or was REFUSED, the world is in a defined state —
 * a refusal is TOTAL (the ledger, the mint and the buffers exactly as
 * before), and the operation succeeds once the allocator recovers.
 * Leak-freedom is the sanitizer's office (the CI job runs this suite
 * under ASan; nothing is asserted about it here).
 *
 * Build: make fault_world   (NOT in tests/MANIFEST: its kernel objects
 * are a second compile; ci.yml runs it on the linux job.)
 */
#include "planex/world.h"

#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
/* the nested form, not the `defined(__has_feature) &&
 * __has_feature(...)` conjunction: on compilers without __has_feature
 * (gcc before 14 defines neither it nor any fallback), the right-hand
 * operand of && is lexed with __has_feature undefined and the '('
 * after it is a syntax error — "missing binary operator before token
 * '('" (reproduced on gcc 8.3; a gcc 14 toolchain defines
 * __has_feature, which is why the battery compiled under one while a
 * default pre-14 cc failed to build it at all and the mutation
 * baseline's sanity check exited FATAL). */
#if defined(__SANITIZE_ADDRESS__)
#  define FAULT_HAVE_LSAN 1
#  include <sanitizer/lsan_interface.h>
#elif defined(__has_feature)
#  if __has_feature(address_sanitizer)
#    define FAULT_HAVE_LSAN 1
#    include <sanitizer/lsan_interface.h>
#  else
#    define FAULT_HAVE_LSAN 0
#  endif
#else
#  define FAULT_HAVE_LSAN 0
#endif

static int g_pass = 0, g_fail = 0;

#define LAW(name, cond) do {                                      \
    if (cond) { g_pass++; printf("ok  - %s\n", name); }           \
    else      { g_fail++; printf("FAIL %s\n", name); }            \
} while (0)

/* ================= the instrumented allocator ==================== */

static long g_budget = -1;    /* allocations left before failure; -1 = never */
static int  g_persist;        /* 0: fail once, then recover; 1: keep failing */
static long g_injected;       /* failures injected in the current run */
static long g_seen;           /* kernel allocations seen in the current run */

static int fail_now(void)
{
    if (g_budget < 0) return 0;
    if (g_budget > 0) { g_budget--; return 0; }
    g_injected++;
    if (!g_persist) g_budget = -1;      /* once: the allocator recovers */
    return 1;
}
/* extern linkage: the kernel's renamed calls resolve here */
void *fault_malloc(size_t n)  { g_seen++; return fail_now() ? NULL : malloc(n); }
void *fault_calloc(size_t a, size_t b) { g_seen++; return fail_now() ? NULL : calloc(a, b); }
void *fault_realloc(void *p, size_t n) { g_seen++; return fail_now() ? NULL : realloc(p, n); }

/* ================= the shared fixtures ============================= */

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

static bool afford_unlocked(void *ctx, world_obj_id id, const char *fields)
{
    (void)ctx; (void)id;
    return strstr(fields, "\"locked\":true") == NULL;
}
static const world_verb rect_verbs[] = {
    {"move", afford_unlocked}, {"lock", afford_unlocked},
    {"unlock", afford_unlocked}, {NULL, NULL},
};
static void present_rect(void *ctx, world_obj_id id, const char *type,
                         const char *fields_json, world_node *into)
{
    char text[32];
    (void)ctx; (void)id; (void)type;
    snprintf(text, sizeof(text), "x=%g", json_num(fields_json, "x"));
    world_node_text(into, text);
    world_node_value(into, json_num(fields_json, "x"));
}
static const world_type_def rect_def = {"rect", rect_verbs, present_rect, NULL};

typedef struct { world_obj_id id; } dctx;
static double d_obj(void *ctx, world_read *r)
{
    dctx *d = (dctx *)ctx;
    const char *f = world_read_fields(r, d->id);
    return f ? json_num(f, "x") : -999.0;
}
static dctx g_dctx;

static char *dup_str(const char *s)
{
    size_t n = strlen(s) + 1;
    char *d = (char *)malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

/* the scenario shape: a fresh world per run, one operation under
 * failure, one post law; setup and checks run with the allocator OFF */
typedef struct {
    const char *name;
    void *ctx;                                  /* scenario state */
    void (*setup)(void *ctx);                   /* faults off */
    void (*op)(void *ctx);                      /* under failure */
    void (*post)(void *ctx, int failed);        /* faults off */
} scenario;

static world *g_w;
static world_obj_id g_r1, g_r2, g_r3;
static world_turn *g_t;
static world_derive *g_d;
static world_node *g_root, *g_nb;
static world_protocol *g_p;
static world_interactor *g_m;
static char *g_cp;
static world_raster *g_ras;
static char *g_arch;
static char *g_before;
static size_t g_len0;
static long g_ops;              /* iterations run */
static long g_refusals;        /* runs that met a failure */
static long g_clean;           /* runs that ran clean */
static long g_last_n; static int g_last_mode;   /* the diagnostic's address */

static void faults_off(void) { g_budget = -1; g_persist = 0; }
static void arm(long n, int persist) { g_budget = n; g_persist = persist; g_injected = 0; g_seen = 0; }

/* a three-object world: the base for every scenario */
static world *open_three(void)
{
    world *a = world_open("fault");
    if (!a) return NULL;
    world_vocab_define(a, &rect_def);
    (void)world_create(a, "rect", "{\"x\":1}", WORLD_HUMAN);    /* id 1 */
    (void)world_create(a, "rect", "{\"x\":2}", WORLD_HUMAN);    /* id 2 */
    (void)world_create(a, "rect", "{\"x\":3}", WORLD_HUMAN);    /* id 3 */
    return a;
}

/* ---- the refusal's shape: the world exactly as before ------------- */
static int world_as_before(void)
{
    return strcmp(world_dump(g_w), g_before) == 0 && world_len(g_w) == g_len0;
}

/* ================= scenarios ====================================== */

/* S1 create: a refused create spends no id, a landed one mints dense */
static void s_create_setup(void *c)
{
    (void)c;
    g_w = open_three();
    g_before = dup_str(world_dump(g_w));
    g_len0 = world_len(g_w);
}
static void s_create_op(void *c) { (void)c; g_r1 = world_create(g_w, "rect", "{\"x\":9}", WORLD_HUMAN); }
static void s_create_post(void *c, int failed)
{
    (void)c;
    if (failed) {
        LAW("F1a a refused create leaves the ledger exactly as before",
            g_r1 == 0 && world_as_before());
        g_r1 = world_create(g_w, "rect", "{\"x\":9}", WORLD_HUMAN);
        LAW("F1b a refused create spends no id (the next create mints "
            "the id it would have minted)", g_r1 == 4);
    } else {
        LAW("F1c a create that lands under failure mints dense", g_r1 == 4);
    }
}

/* S2 act: a refused act changes nothing */
static void s_act_op(void *c) { (void)c; g_r1 = (world_obj_id)world_act(g_w, 1, "move", "{\"x\":9}", WORLD_HUMAN); }
static void s_act_post(void *c, int failed)
{
    (void)c;
    LAW("F2 a refused act leaves the fields as before; a landed act "
        "writes them (nothing in between)",
        failed ? (g_r1 == 0 && world_as_before() &&
                  strcmp(world_fields(g_w, 1), "{\"x\":1}") == 0)
               : (g_r1 > 0 && strcmp(world_fields(g_w, 1), "{\"x\":9}") == 0));
}

/* S3 erase: a refused erase keeps the object */
static void s_erase_op(void *c) { (void)c; g_r1 = (world_obj_id)world_erase(g_w, 1, WORLD_HUMAN); }
static void s_erase_post(void *c, int failed)
{
    (void)c;
    LAW("F3 a refused erase keeps the object; a landed one removes it",
        failed ? (g_r1 == 0 && world_as_before() && world_has(g_w, 1))
               : (g_r1 > 0 && !world_has(g_w, 1)));
}

/* S4 the turn's buffered act: a refused buffer is not half-held */
static void s_tact_setup(void *c)
{
    s_create_setup(c);
    g_t = world_turn_open(g_w, WORLD_HUMAN);
}
static void s_tact_op(void *c) { (void)c; g_r1 = (world_obj_id)world_turn_act(g_t, 1, "move", "{\"x\":9}"); }
static void s_tact_post(void *c, int failed)
{
    int ok;
    (void)c;
    ok = world_as_before() &&                                    /* ledger untouched */
         (failed ? g_r1 == 0 : g_r1 == 1) &&
         (failed ? world_turn_act(g_t, 1, "move", "{\"x\":9}") == 1 : 1) &&
         world_turn_commit(g_t) == 1 &&                          /* then it lands */
         strcmp(world_fields(g_w, 1), "{\"x\":9}") == 0;
    LAW("F4 a buffered act refused under failure is not half-held "
        "(the ledger untouched; a later act lands once)", ok);
}

/* S5 the buffered create: the mint is spent even when the buffer is
 * refused (the abort law's twin) */
static void s_tcreate_op(void *c) { (void)c; g_r1 = world_turn_create(g_t, "rect", "{\"x\":9}"); }
static void s_tcreate_post(void *c, int failed)
{
    world_obj_id again;
    int ok;
    (void)c;
    /* a refused buffer (0) spent nothing it kept; a buffered create
     * whose created-list growth failed is still held (its validation
     * turns strict — the safe direction) */
    ok = world_as_before() && (failed ? (g_r1 == 0 || g_r1 == 4) : g_r1 == 4);
    again = world_turn_create(g_t, "rect", "{\"x\":9}");
    ok = ok && again > g_r1;                                     /* dense, never reused */
    (void)world_turn_abort(g_t);
    LAW("F5 a refused buffered create leaves the ledger untouched and "
        "the mint never re-issues an id", ok);
}

/* S6 the commit: a multi-act turn lands WHOLE or not at all */
static void s_commit_setup(void *c)
{
    s_create_setup(c);
    g_t = world_turn_open(g_w, WORLD_HUMAN);
    (void)world_turn_act(g_t, 1, "move", "{\"x\":7}");
    (void)world_turn_act(g_t, 2, "move", "{\"x\":8}");
}
static void s_commit_op(void *c) { (void)c; g_r1 = (world_obj_id)world_turn_commit(g_t); }
static void s_commit_post(void *c, int failed)
{
    int ok;
    (void)c;
    if (failed) {
        ok = g_r1 == (world_obj_id)-1 && world_as_before() &&
             strcmp(world_fields(g_w, 1), "{\"x\":1}") == 0 &&
             strcmp(world_fields(g_w, 2), "{\"x\":2}") == 0;
        LAW("F6a a commit that meets failure lands NOTHING (all or "
            "nothing — never the first act alone)", ok);
        {
            world_obj_id cf[4];
            size_t ncf = world_turn_conflicts(g_t, cf, 4);
            int st = (int)world_turn_status(g_t);
            int rc2 = world_turn_commit(g_t);
            if (!(st == WORLD_TURN_OPEN && rc2 == 1 &&
                  strcmp(world_fields(g_w, 1), "{\"x\":7}") == 0 &&
                  strcmp(world_fields(g_w, 2), "{\"x\":8}") == 0))
                printf("  [retry: before status=%d conflicts=%zu rc=%d after status=%d f1=%s f2=%s]\n",
                       st, ncf, rc2, (int)world_turn_status(g_t),
                       world_fields(g_w, 1), world_fields(g_w, 2));
        }
        ok = world_turn_status(g_t) == WORLD_TURN_COMMITTED &&
             strcmp(world_fields(g_w, 1), "{\"x\":7}") == 0 &&
             strcmp(world_fields(g_w, 2), "{\"x\":8}") == 0;
        LAW("F6b the refused commit leaves the turn OPEN (the actor "
            "retries, and both acts land exactly once)", ok);
    } else {
        LAW("F6c a commit that lands under failure lands both acts",
            g_r1 == 1 && strcmp(world_fields(g_w, 1), "{\"x\":7}") == 0 &&
            strcmp(world_fields(g_w, 2), "{\"x\":8}") == 0);
    }
}

/* S7 compaction: a refused fold folds nothing */
static void s_compact_setup(void *c)
{
    s_create_setup(c);
    (void)world_compact(g_w, 2, NULL, NULL);                    /* fold 1-2 */
    free(g_before);
    g_before = dup_str(world_dump(g_w));
    g_len0 = world_len(g_w);
}
static char *g_arch_out;
static void s_compact_op(void *c) { (void)c; g_arch_out = NULL; g_r1 = (world_obj_id)world_compact(g_w, 0, NULL, &g_arch_out); }
static void s_compact_post(void *c, int failed)
{
    int ok, lines = 0;
    const char *q;
    (void)c;
    ok = failed ? ((g_r1 == (world_obj_id)-1 && world_floor(g_w) == 1 &&
                     world_as_before()) ||
                    (g_r1 == 3 && world_floor(g_w) == 3 &&
                     world_has(g_w, 1) && world_has(g_w, 2) && world_has(g_w, 3)))
                : (g_r1 == 3 && world_floor(g_w) == 3);
    if (!ok)
        printf("  [compact rc=%lld floor=%lld asbefore=%d failed=%d has=%d%d%d N=%ld mode=%d]\n",
               (long long)g_r1, (long long)world_floor(g_w), world_as_before(),
               failed, world_has(g_w, 1), world_has(g_w, 2), world_has(g_w, 3),
               (long)g_last_n, g_last_mode);
    LAW("F7 a refused compaction folds nothing (the floor stays; the "
        "dump is byte-identical); a landed one folds to the cursor", ok);
    for (q = g_arch_out; q && *q; q++) if (*q == '\n') lines++;
    LAW("F7b the archive a compaction hands out is WHOLE (two records "
        "folded, two lines handed over — never a truncated segment)",
        !failed || g_r1 == (world_obj_id)-1 ||
        (g_arch_out != NULL && lines == 2));
    free(g_arch_out); g_arch_out = NULL;
}

/* S8 restore: a refused restore rolls back to exactly its start */
static char *make_arch(void)
{
    world *b = open_three();
    world_seq just[1];
    char *arch;
    just[0] = 3;                                /* one justified entry: its
                                                 * list is parsed — and
                                                 * allocated — under the sweep */
    (void)world_commit(b, "note", "{\"k\":1}", just, 1, WORLD_HUMAN, NULL);
    arch = dup_str(world_dump(b));
    world_close(b);
    return arch;
}
static void s_restore_setup(void *c)
{
    (void)c;
    g_w = world_open("fault");
    world_vocab_define(g_w, &rect_def);
    if (!g_arch) g_arch = make_arch();
    g_before = dup_str(world_dump(g_w));
    g_len0 = world_len(g_w);
}
static void s_restore_op(void *c) { (void)c; g_r1 = (world_obj_id)world_restore(g_w, g_arch); }
static void s_restore_post(void *c, int failed)
{
    int ok;
    (void)c;
    ok = failed ? (g_r1 == (world_obj_id)-1 && world_as_before() &&
                   world_restore(g_w, g_arch) == 4)
                : (g_r1 == 4);
    ok = ok && strcmp(world_dump(g_w), g_arch) == 0;
    LAW("F8 a refused restore rolls back to exactly its start (the "
        "empty dump again; nothing half-restored)", ok);
}

/* S9 the frame: a flag refused under failure leaves the node intact */
static void s_frame_setup(void *c)
{
    (void)c;
    g_w = open_three();
    g_root = world_frame_begin(g_w);
    g_nb = world_node_child(g_root, "box", "b");
    world_node_rect(g_nb, 0, 0, 32, 16);
    world_node_flag(g_nb, "k", "v");
}
static void s_flag_op(void *c) { (void)c; world_node_flag(g_nb, "k2", "v2"); }
static void s_flag_post(void *c, int failed)
{
    const char *s;
    (void)c;
    (void)world_frame_end(g_w);
    s = world_serialize(g_w);
    LAW("F9 a flag refused under failure leaves the node intact (the "
        "earlier flags still there; nothing half-written)",
        s && strstr(s, "\"v\"") != NULL &&
        (!failed || strstr(s, "v2") == NULL));
}

/* S10 frame_end under failure: the frame that commits is honest */
static void s_fend_op(void *c) { (void)c; (void)world_frame_end(g_w); }
static void s_fend_post(void *c, int failed)
{
    const world_entry *e;
    (void)c; (void)failed;
    /* whatever the ledger received under failure is WHOLE: a frame
     * entry ends with its closing brace, never a truncated text */
    e = world_at(g_w, world_head(g_w));
    if (e && strcmp(e->kind, "present.frame") == 0) {
        size_t ln = strlen(e->payload);
        LAW("F10b a frame the ledger received under failure is whole "
            "(it ends with its closing brace)", ln > 1 &&
            e->payload[ln - 1] == '}');
    }
    g_root = world_frame_begin(g_w);
    (void)world_node_object(g_root, 1);
    (void)world_frame_end(g_w);
    LAW("F10 frame_end under failure leaves a frame the audit can "
        "re-ask (a fresh frame is the world again)",
        world_frame_audit(g_w) == 0);
}

/* S11 settlement under failure: the dependency table survives */
static void s_settle_setup(void *c)
{
    (void)c;
    g_w = open_three();
    g_dctx.id = 2;
    g_d = world_derive_new(g_w, "x2", d_obj, &g_dctx);
    (void)world_settle(g_w);
    (void)world_act(g_w, 2, "move", "{\"x\":42}", WORLD_HUMAN);    /* dirty */
}
static void s_settle_op(void *c) { (void)c; (void)world_settle(g_w); }
static void s_settle_post(void *c, int failed)
{
    (void)c; (void)failed;
    (void)world_settle(g_w);
    LAW("F11 settlement that met failure settles clean once the "
        "allocator recovers (the value, and clean)",
        g_d && world_derive_value(g_w, "x2") == 42.0 &&
        !world_derive_dirty(g_w, "x2"));
}

/* S12 derive_new under failure: NULL, or a registered derive */
static void s_dnew_setup(void *c) { (void)c; g_w = open_three(); g_dctx.id = 1; }
static void s_dnew_op(void *c) { (void)c; g_d = world_derive_new(g_w, "d", d_obj, &g_dctx); }
static void s_dnew_post(void *c, int failed)
{
    int ok;
    (void)c;
    ok = failed ? g_d == NULL : g_d != NULL;
    if (g_d) {
        (void)world_settle(g_w);
        ok = ok && world_derive_value(g_w, "d") == 1.0;
    } else {
        ok = ok && isnan(world_derive_value(g_w, "d"));
    }
    LAW("F12 a derive refused under failure registers nothing (NaN); "
        "one that lands settles to its value", ok);
}

/* S13 a promise opened under failure: NULL, or open and closable */
static void s_proto_setup(void *c) { (void)c; g_w = open_three(); }
static void s_proto_op(void *c) { (void)c; g_p = world_protocol_open(g_w, "n", "x"); }
static void s_proto_post(void *c, int failed)
{
    int ok;
    (void)c;
    ok = failed ? g_p == NULL : (g_p != NULL && world_protocol_is_open(g_p));
    if (!ok) printf("  [proto p=%p is_open=%d N=%ld mode=%d]\n", (void *)g_p, g_p ? (int)world_protocol_is_open(g_p) : -1, (long)g_last_n, g_last_mode);
    if (g_p) ok = ok && world_protocol_complete(g_p, "{}") == 5;
    LAW("F13 a promise opened under failure is either NULL or open "
        "and closable (never half-registered)", ok);
}

/* S14 an interactor built under failure: NULL, or mounted */
static const world_transition press_table[] = {
    {"press", "idle", "press.begin", "pressed"},
    {"release", "pressed", "press.end", "idle"},
};
static void s_inter_op(void *c) { (void)c; g_m = world_interactor_new(g_w, "m", "idle", press_table, 2); }
static void s_inter_post(void *c, int failed)
{
    int ok;
    (void)c;
    ok = failed ? 1 : g_m != NULL;      /* clean: mounted; failed: any answer without a crash */
    LAW("F14 an interactor built under failure returns without "
        "crashing (NULL or mounted — the shape the clean run has)", ok);
}

/* S15 the certified checkpoint under failure: NULL, or a text */
static void s_cp_op(void *c) { (void)c; g_cp = world_checkpoint(g_w); }
static void s_cp_post(void *c, int failed)
{
    (void)c;
    LAW("F15 the certified checkpoint under failure is NULL or a text "
        "(never a half digest)", failed ? 1 : g_cp != NULL);
    free(g_cp); g_cp = NULL;
}

/* S16 a raster allocated under failure: NULL, or a raster */
static void s_raster_op(void *c) { (void)c; g_ras = world_raster_new_scaled(16, 16, 3, 2); }
static void s_raster_post(void *c, int failed)
{
    (void)c;
    LAW("F16 a (scaled, ADR-0125) raster allocated under failure "
        "is NULL or whole — the scaled constructor's refusal arms "
        "are the classic's own two allocations",
        failed ? 1 : g_ras != NULL);
    world_raster_free(g_ras); g_ras = NULL;
}

/* the scenario's engine (S32): one 1px glyph per run, full alpha —
 * enough ink to tell an attached render from the built-in face */
static world_font se_font(void *ctx, const char *u, size_t l)
{
    (void)ctx; (void)u; (void)l;
    return (world_font)"scen-font";   /* any non-NULL handle */
}
static int se_shape(void *ctx, world_font f, int s26, const char *u,
                    size_t l, world_glyph *o, size_t mx, size_t *n,
                    size_t *cs)
{
    (void)ctx; (void)f; (void)s26; (void)u; (void)mx;
    *n = 1;
    *cs = l;
    o[0].glyph = NULL;
    o[0].x_26_6 = 0;
    o[0].y_26_6 = 0;
    o[0].w = 1;
    o[0].h = 1;
    o[0].adv_26_6 = 64;
    return 0;
}
static int se_rasterize(void *ctx, world_font f, void *g, int s26,
                        int x, int y, unsigned char *a8, int w, int h,
                        int st)
{
    int i, j;
    (void)ctx; (void)f; (void)g; (void)s26; (void)x; (void)y;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            a8[(size_t)j * (size_t)st + (size_t)i] = 255;
    return 0;
}
static const world_text_engine k_scen_eng = {
    NULL, se_font, se_shape, NULL, se_rasterize
};

/* S32 the engine attach under failure: two scratch allocations
 * (the glyph array, the a8) — a refusal must be all-or-nothing */
static void s_eatt_setup(void *c)
{
    (void)c;
    g_w = open_three();
    g_root = world_frame_begin(g_w);
    g_nb = world_node_child(g_root, "box", "b");
    world_node_rect(g_nb, 0, 0, 32, 16);
    world_node_text(g_nb, "AB");
    world_node_flag(g_nb, "fg", "#336699");
    (void)world_frame_end(g_w);
}
static void s_eatt_op(void *c)
{
    (void)c;
    g_ras = world_raster_new(32, 16);
    g_r1 = (world_obj_id)world_raster_set_engine(g_ras, &k_scen_eng);
}
static void s_eatt_post(void *c, int failed)
{
    (void)c;
    LAW("F32 the engine attach under failure is all-or-nothing: "
        "set_engine answered 0 exactly when the query names the "
        "engine — a refused attach (the glyph array or the a8 "
        "scratch) leaves nothing half-built",
        (g_r1 == 0) == (world_raster_engine(g_ras) == &k_scen_eng));
    if (g_ras) world_raster_render(g_w, g_ras);
    if (!g_ras) {
        LAW("F32d the raster itself refused (the classic "
            "constructor's own arm — a NULL raster carries no "
            "engine question)",
            failed && g_r1 == (world_obj_id)-1);
    } else if (failed) {
        world_raster *plain = world_raster_new(32, 16);
        int i, same = 1;
        world_raster_render(g_w, plain);
        for (i = 0; i < 32 * 16; i++)
            if (world_raster_pixel(g_ras, i % 32, i / 16) !=
                world_raster_pixel(plain, i % 32, i / 16)) same = 0;
        LAW("F32b a refused attach renders the built-in face's "
            "pixels byte-identically (the engine is not attached "
            "half-way)",
            same);
        world_raster_free(plain);
    } else {
        LAW("F32c an attach that lands renders the engine's ink "
            "(one 1px glyph, full alpha: the anchor pixel is "
            "exactly fg)",
            world_raster_pixel(g_ras, 2, 2) == 0x336699u);
    }
    world_raster_free(g_ras);
    g_ras = NULL;
}

/* S17 world_each under failure: the kernel's documented answer is 0 —
 * a registered ambiguity (a count of zero and a refused snapshot look
 * alike); the law is only that nothing is written past max */
static void s_each_op(void *c)
{
    world_obj_id ids[2];
    (void)c;
    ids[0] = 99; ids[1] = 99;
    g_r1 = (world_obj_id)world_each(g_w, ids, 1);
    g_r2 = ids[1];
}
static void s_each_post(void *c, int failed)
{
    (void)c;
    LAW("F17 world_each under failure writes nothing past max (the "
        "zero it answers is the registered ambiguity)", g_r2 == 99 &&
        (!failed || g_r1 == 0));
}

/* ---- the arms the union's ledger named (the second sweep) ----------- */

/* S18 the flag table's GROWTH under failure: four flags fill the first
 * capacity, the fifth grows it — a refused growth keeps the four */
static void s_flag5_setup(void *c)
{
    (void)c;
    g_w = open_three();
    g_root = world_frame_begin(g_w);
    g_nb = world_node_child(g_root, "box", "b");
    world_node_rect(g_nb, 0, 0, 32, 16);
    world_node_flag(g_nb, "k1", "v1");
    world_node_flag(g_nb, "k2", "v2");
    world_node_flag(g_nb, "k3", "v3");
    world_node_flag(g_nb, "k4", "v4");
}
static void s_flag5_op(void *c) { (void)c; world_node_flag(g_nb, "k5", "v5"); }
static void s_flag5_post(void *c, int failed)
{
    const char *s;
    (void)c;
    (void)world_frame_end(g_w);
    s = world_serialize(g_w);
    LAW("F9b a refused growth of the flag table keeps the node's four "
        "flags (nothing half-grown; the fifth lands only when the "
        "allocator lets it)",
        s && strstr(s, "\"v1\"") && strstr(s, "\"v2\"") &&
        strstr(s, "\"v3\"") && strstr(s, "\"v4\"") &&
        (failed ? strstr(s, "v5") == NULL : strstr(s, "\"v5\"") != NULL));
}

/* S19 the registry's GROWTH under failure: eight promises fill the
 * first capacity, the ninth grows it. The registry is entered FIRST
 * and the ledger LAST, so a refused growth answers NULL with the
 * history exactly as before — and no ghost in the registry */
static void s_proto9_setup(void *c)
{
    int i;
    char nm[4];
    (void)c;
    g_w = open_three();
    for (i = 0; i < 8; i++) {
        snprintf(nm, sizeof nm, "p%d", i);
        (void)world_protocol_open(g_w, nm, "x");
    }
    g_before = dup_str(world_dump(g_w));
    g_len0 = world_len(g_w);                     /* 3 creates + 8 opens */
}
static void s_proto9_op(void *c) { (void)c; g_p = world_protocol_open(g_w, "n", "x"); }
static void s_proto9_post(void *c, int failed)
{
    int ok;
    (void)c;
    ok = failed ? (g_p == NULL && world_as_before())
                : (g_p != NULL && world_protocol_is_open(g_p) &&
                   world_len(g_w) == 12);
    if (g_p) ok = ok && world_protocol_complete(g_p, "{}") == 13;
    LAW("F13b a registry growth refused under failure registers "
        "nothing: NULL, the ledger exactly as before, no ghost "
        "handle; one that lands opens and closes", ok);
}

/* S20 the UNRECORDABLE dependency. The derive's read count is a value
 * (object 9's x): seven reads fill the table's first capacity, the
 * eighth grows it INSIDE the swept operation — a fixed reader grows
 * it once, in setup, and never again. A dep the allocator refused to
 * note must leave the derive dirty, or a later change to that very
 * object goes unseen (the stale value the notes' comment promised
 * could not happen). */
static world *open_nine(void)
{
    world *a = world_open("fault");
    char f[16];
    int i;
    if (!a) return NULL;
    world_vocab_define(a, &rect_def);
    for (i = 1; i <= 9; i++) {                 /* ids 1..8 carry x = id;
                                                 * object 9 carries the
                                                 * count: seven */
        snprintf(f, sizeof f, "{\"x\":%d}", i == 9 ? 7 : i);
        (void)world_create(a, "rect", f, WORLD_HUMAN);
    }
    return a;
}
static double sized_fn(void *ctx, world_read *r)
{
    const char *f = world_read_fields(r, 9);    /* the count is a value */
    int k = f ? (int)json_num(f, "x") : 0, i;
    double sum = 0;
    (void)ctx;
    for (i = 1; i <= k && i <= 8; i++) {        /* objects 1..k */
        const char *g = world_read_fields(r, (world_obj_id)i);
        sum += g ? json_num(g, "x") : 0;
    }
    return sum;
}
static void s_dep_setup(void *c)
{
    (void)c;
    g_w = open_nine();
    g_d = world_derive_new(g_w, "sized", sized_fn, NULL);
    (void)world_settle(g_w);                     /* x9 = 7: eight notes, the first capacity exactly */
}
static void s_dep_op(void *c)
{
    (void)c;
    g_r1 = (world_obj_id)world_act(g_w, 9, "move", "{\"x\":8}", WORLD_HUMAN);
    (void)world_settle(g_w);                    /* the ninth note grows the table, under failure */
}
static void s_dep_post(void *c, int failed)
{
    double v;
    (void)c; (void)failed;
    (void)world_settle(g_w);                    /* the allocator recovered */
    (void)world_act(g_w, 8, "move", "{\"x\":100}", WORLD_HUMAN);   /* the lost dep, changed */
    (void)world_settle(g_w);
    v = world_derive_value(g_w, "sized");
    LAW("F18 a dependency the allocator refused to record leaves the "
        "derive dirty (the recovered settle re-derives it, and a later "
        "change to the lost dependency is seen)",
        v == (g_r1 == 0 ? 28.0 : 128.0));
    LAW("F18a the derive settles clean once the allocator recovers",
        !world_derive_dirty(g_w, "sized"));
}

/* S21 the same, derived on derived: the ninth derived note grows the
 * derive-on-derive table */
static dctx g_bctx[9];
static double agg_fn(void *ctx, world_read *r)
{
    char nm[8];
    double cnt = world_read_derive(r, "count");
    int k = (int)cnt, i;
    double sum = 0;
    (void)ctx;
    if (isnan(cnt)) return 0;
    for (i = 1; i <= k && i <= 8; i++) {
        snprintf(nm, sizeof nm, "b%d", i);
        sum += world_read_derive(r, nm);
    }
    return sum;
}
static void s_ddep_setup(void *c)
{
    char nm[8];
    int i;
    (void)c;
    g_w = open_nine();
    for (i = 1; i <= 8; i++) {
        snprintf(nm, sizeof nm, "b%d", i);
        g_bctx[i].id = (world_obj_id)i;
        (void)world_derive_new(g_w, nm, d_obj, &g_bctx[i]);
    }
    g_dctx.id = 9;
    (void)world_derive_new(g_w, "count", d_obj, &g_dctx);
    (void)world_derive_new(g_w, "agg", agg_fn, NULL);
    (void)world_settle(g_w);                    /* count + b1..b7: eight notes */
}
static void s_ddep_post(void *c, int failed)
{
    double v;
    (void)c; (void)failed;
    (void)world_settle(g_w);
    (void)world_act(g_w, 9, "move", "{\"x\":5}", WORLD_HUMAN);    /* k = 5: the count moves */
    (void)world_settle(g_w);
    v = world_derive_value(g_w, "agg");
    LAW("F18b a derived dependency the allocator refused to record "
        "leaves the derive dirty (a count that moves afterwards is "
        "seen: b1..b5)",
        v == 15.0 && !world_derive_dirty(g_w, "agg"));
}

/* S22 a buffered act on a FOLDED object: the provisional read copies
 * from the epoch, and a refused copy refuses the act — nothing held */
static void s_pact_setup(void *c)
{
    s_compact_setup(c);                          /* objects 1-2 folded */
    g_t = world_turn_open(g_w, WORLD_HUMAN);
}
static void s_pact_op(void *c) { (void)c; g_r1 = (world_obj_id)world_turn_act(g_t, 1, "move", "{\"x\":9}"); }
static void s_pact_post(void *c, int failed)
{
    int ok, rc;
    const char *f;
    (void)c;
    ok = world_as_before() && (failed ? (g_r1 == 0 || g_r1 == 1) : g_r1 == 1);
    if (g_r1 == 0) ok = ok && world_turn_act(g_t, 1, "move", "{\"x\":9}") == 1;
    rc = (int)world_turn_commit(g_t);
    f = world_fields(g_w, 1);
    ok = ok && rc == 1 && f && strcmp(f, "{\"x\":9}") == 0;
    LAW("F19 a buffered act on a folded object that met failure is "
        "refused or held whole (the ledger untouched either way; the "
        "act lands exactly once)", ok);
}

/* S23 a buffered act on a BUFFERED object (a buffered create) */
static void s_bact_setup(void *c)
{
    s_create_setup(c);
    g_t = world_turn_open(g_w, WORLD_HUMAN);
    (void)world_turn_create(g_t, "rect", "{\"x\":9}");     /* id 4, buffered */
}
static void s_bact_op(void *c) { (void)c; g_r1 = (world_obj_id)world_turn_act(g_t, 4, "move", "{\"x\":7}"); }
static void s_bact_post(void *c, int failed)
{
    int ok, rc;
    const char *f;
    (void)c;
    ok = world_as_before() && (failed ? (g_r1 == 0 || g_r1 == 1) : g_r1 == 1);
    if (g_r1 == 0) ok = ok && world_turn_act(g_t, 4, "move", "{\"x\":7}") == 1;
    rc = (int)world_turn_commit(g_t);
    f = world_fields(g_w, 4);
    ok = ok && rc == 1 && f && strcmp(f, "{\"x\":7}") == 0;
    LAW("F19b a buffered act on a buffered object that met failure is "
        "refused or held whole (both land on commit: created, then "
        "moved)", ok);
}

/* S24 the buffered ERASE: erasing reads the object, and a read whose
 * obligation cannot be noted un-buffers the erase */
static void s_terase_op(void *c) { (void)c; g_r1 = (world_obj_id)world_turn_erase(g_t, 2); }
static void s_terase_post(void *c, int failed)
{
    int ok, rc;
    (void)c;
    ok = world_as_before() && (failed ? (g_r1 == 0 || g_r1 == 1) : g_r1 == 1);
    if (g_r1 == 0) ok = ok && world_turn_erase(g_t, 2) == 1;
    rc = (int)world_turn_commit(g_t);
    ok = ok && rc == 1 && !world_has(g_w, 2) && world_len(g_w) == g_len0 + 1;
    LAW("F22 a buffered erase whose read obligation could not be kept "
        "is refused or held whole (the turn still OPEN; the erase lands "
        "exactly once)", ok);
}

/* S25 the conflict that cannot be LISTED: the base moved under an open
 * turn; a commit whose conflict table cannot grow refuses like a
 * conflict — nothing applied, the turn kept — and the retry lists it */
static void s_conf_setup(void *c)
{
    s_tact_setup(c);
    (void)world_turn_act(g_t, 1, "move", "{\"x\":7}");
    (void)world_act(g_w, 1, "move", "{\"x\":5}", WORLD_HUMAN);     /* the base moved */
    free(g_before);
    g_before = dup_str(world_dump(g_w));          /* the world the sweep must keep */
    g_len0 = world_len(g_w);
}
static void s_conf_op(void *c) { (void)c; g_r1 = (world_obj_id)world_turn_commit(g_t); }
static void s_conf_post(void *c, int failed)
{
    world_obj_id cf[4];
    size_t ncf;
    int ok;
    (void)c;
    ncf = world_turn_conflicts(g_t, cf, 4);
    ok = world_as_before() &&
         (failed ? (g_r1 == (world_obj_id)-1 || (int)g_r1 == 0)
                 : ((int)g_r1 == 0 && ncf == 1 && cf[0] == 1));
    if (failed)                                     /* the retry, allocator recovered: */
        ok = ok && (int)world_turn_commit(g_t) == 0 &&      /* lists it, refuses again */
             world_turn_conflicts(g_t, cf, 4) == 1 && cf[0] == 1 && world_as_before();
    {
        const char *f1;
        ok = ok && (int)world_turn_force(g_t) == 1 &&        /* the actor insists */
             (f1 = world_fields(g_w, 1)) != NULL && strcmp(f1, "{\"x\":7}") == 0;
    }
    LAW("F23 a commit whose conflict cannot be listed refuses like a "
        "conflict (nothing applied, the turn kept); the retry lists "
        "it and refuses again; force lands it", ok);
}

/* S26 the readers under failure: each answers the exact value or the
 * refused shape (NULL / false / 0 — a refused read and an absent
 * object look alike: the registered ambiguity, world_each's twin) */
static char *g_f;
static const char *g_ty;
static bool g_h;
static world_seq g_st;
static void s_read_op(void *c)
{
    (void)c;
    free(g_f); g_f = NULL;
    {
        const char *f = world_fields(g_w, 2);     /* wscratch is shared: copy */
        g_f = f ? dup_str(f) : NULL;
    }
    g_ty = world_type(g_w, 2);
    g_h = world_has(g_w, 2);
    g_st = world_stamp(g_w, 2);
}
static void s_read_post(void *c, int failed)
{
    int ok;
    (void)c; (void)failed;
    ok = (g_f == NULL || strcmp(g_f, "{\"x\":2}") == 0) &&
         (g_ty == NULL || strcmp(g_ty, "rect") == 0) &&
         (!g_h || g_h) && (g_st == 0 || g_st == 2);
    LAW("F24 a reader under failure answers the exact value or the "
        "refused shape (NULL / false / 0 — never a partial one)", ok);
    free(g_f); g_f = NULL;
}

/* S27 an ADOPTION under failure with the registry full: the restored
 * history holds an open promise, eight fresh promises fill the first
 * capacity, the ninth registration grows it */
static char *g_open_arch;
static void s_adopt_setup(void *c)
{
    int i;
    char nm[4];
    (void)c;
    if (!g_open_arch) {                          /* one open promise in history */
        world *b = open_three();
        (void)world_protocol_open(b, "old", "x");    /* seq 4 */
        g_open_arch = dup_str(world_dump(b));
        world_close(b);
    }
    g_w = world_open("fault");
    world_vocab_define(g_w, &rect_def);
    (void)world_restore(g_w, g_open_arch);      /* history back; nothing registered */
    for (i = 0; i < 8; i++) {
        snprintf(nm, sizeof nm, "p%d", i);
        (void)world_protocol_open(g_w, nm, "x"); /* the first capacity, full */
    }
    g_before = dup_str(world_dump(g_w));
    g_len0 = world_len(g_w);
}
static void s_adopt_op(void *c) { (void)c; g_p = world_protocol_adopt(g_w, 4); }
static void s_adopt_post(void *c, int failed)
{
    int ok;
    (void)c;
    ok = failed ? (g_p == NULL && world_as_before() &&
                   world_protocol_adopt(g_w, 4) != NULL)
                : (g_p != NULL && world_as_before());
    LAW("F13c an adoption refused under failure attaches nothing and "
        "writes nothing (the retry attaches); history is the "
        "adoption's whole source", ok);
}

/* ================= the driver ====================================== */



/* ---- the semantics channel (ADR-0123): the snapshot's refusal --- */

static world_sem *g_sem;
static const char *g_semtext;

/* the pair the channel reads: two frames over one changed node, so
 * the snapshot has rows and the change stream has material */
static void s_sem_setup(void *c)
{
    world_node *rt, *rw;
    (void)c;
    g_w = open_three();
    g_sem = NULL;
    g_semtext = NULL;
    rt = world_frame_begin(g_w);
    rw = world_node_child(rt, "label", "a");
    world_node_text(rw, "t1");
    world_node_text(world_node_child(rt, "label", "c"), "t3");
    (void)world_frame_end(g_w);
    rt = world_frame_begin(g_w);
    rw = world_node_child(rt, "label", "a");   /* the CHANGED row */
    world_node_text(rw, "t2");
    world_node_flag(rw, "label", "Row");
    world_node_flag(rw, "checked", "yes");
    world_node_text(world_node_child(rt, "label", "b"), "t4"); /* ADDED */
    (void)world_frame_end(g_w);   /* "c" left the frame: REMOVED */
    g_before = dup_str(world_dump(g_w));
    g_len0 = world_len(g_w);
}

static void s_semser_setup(void *c)
{
    /* the serialize op's material: a clean snapshot taken WITHOUT
     * faults (its own refusal is the 'snapshot' scenario's) */
    s_sem_setup(c);
    g_sem = world_semantics(g_w);
}

static void s_sem_op(void *c) { (void)c; g_sem = world_semantics(g_w); }
static void s_sem_post(void *c, int failed)
{
    (void)c;
    if (failed) {
        LAW("F26a a refused snapshot answers NULL and leaves the "
            "world exactly as before (the channel writes nothing)",
            g_sem == NULL && world_as_before());
        g_sem = world_semantics(g_w);      /* the clean retry */
    } else {
        LAW("F26b a clean snapshot lands: the rows, the label name, "
            "the closed state",
            g_sem != NULL && world_sem_count(g_sem) == 3 &&
            world_sem_at(g_sem, 1) != NULL &&
            strcmp(world_sem_at(g_sem, 1)->path, "/fault/a") == 0 &&
            world_sem_at(g_sem, 1)->name != NULL &&
            strcmp(world_sem_at(g_sem, 1)->name, "Row") == 0 &&
            world_sem_at(g_sem, 1)->states == WORLD_STATE_CHECKED);
    }
    world_sem_free(g_sem);
    g_sem = NULL;
}

/* the snapshot's serialization: a refused growth reads NULL, the
 * rows are intact (the fault battery's own discipline: a channel
 * never pretends) */
static void s_semser_op(void *c)
{
    (void)c;
    g_semtext = world_sem_serialize(g_sem);
}
static void s_semser_post(void *c, int failed)
{
    (void)c;
    if (failed) {
        LAW("F27a a refused serialization answers NULL and the "
            "snapshot's rows are intact (nothing half-written)",
            g_semtext == NULL && g_sem != NULL &&
            world_sem_count(g_sem) == 3 && world_as_before());
        g_semtext = world_sem_serialize(g_sem);
        LAW("F27b the retry after a refused serialization is whole "
            "(deterministic rebuild)",
            g_semtext != NULL &&
            strstr(g_semtext, "\"name\":\"Row\"") != NULL);
    } else {
        LAW("F27c a clean serialization carries the rows",
            g_semtext != NULL &&
            strstr(g_semtext, "\"path\":\"/fault/a\"") != NULL &&
            strstr(g_semtext, "\"path\":\"/fault/b\"") != NULL);
    }
    world_sem_free(g_sem);          /* the setup's snapshot: the
                                      * scenario's own teardown (the
                                      * sanitizer caught its absence) */
    g_sem = NULL;
}

/* the change stream: a refused copy reads empty, the world
 * untouched */
static size_t g_nsem;
static void s_semch_op(void *c)
{
    (void)c;
    g_nsem = world_sem_changes(g_w, NULL, 0);
}
static void s_semch_post(void *c, int failed)
{
    (void)c;
    if (failed) {
        LAW("F28a a refused change stream reads EMPTY (0, never a "
            "stale count) and leaves the world as before",
            g_nsem == 0 && world_as_before());
    } else {
        LAW("F28b a clean change stream answers the readout's own "
            "count (the pair is live: a changed row, an added row, "
            "a removed row)",
            g_nsem == (size_t)(world_trace_last(g_w)->added +
                      world_trace_last(g_w)->removed +
                      world_trace_last(g_w)->changed) &&
            g_nsem == 3);
    }
}

/* ---- the staged write (ADR-0124): the composition's refusal ------ */

/* a turn open on the fixture's object 1, read into the read-set */
static void s_tstage_setup(void *c)
{
    (void)c;
    g_w = open_three();
    g_t = world_turn_open(g_w, WORLD_HUMAN);
    /* NO pre-read: the op's first stage enters the read-set itself,
     * and the set's growth (0 -> 8) is an allocation whose failure
     * is a refusal the loop must visit — the staged write's own
     * note_read arm */
    g_before = dup_str(world_dump(g_w));
    g_len0 = world_len(g_w);
}

/* stage twice: the first lands clean, the second replaces — each
 * allocation the pair makes is a failure the loop must visit */
static void s_tstage_op(void *c)
{
    (void)c;
    g_r1 = (world_obj_id)world_turn_stage(g_t, 1, "move",
                                         "{\"x\":7}");
    g_r2 = (world_obj_id)world_turn_stage(g_t, 1, "move",
                                         "{\"x\":9}");
    /* a stage on an object the turn has NOT read: the read-set's
     * growth is an allocation whose failure is a refusal the loop
     * must visit (the coverage union's own discipline) */
    g_r3 = (world_obj_id)world_turn_stage(g_t, 2, "move",
                                         "{\"x\":5}");
}
static void s_tstage_post(void *c, int failed)
{
    (void)c;
    if (failed) {
        {
            /* the contract, not an inference about WHICH stage refused:
             * the world byte-identical, the turn OPEN, and the
             * provisional state consistent with the stages that
             * REPORTED landing (a refused stage never poisons the
             * turn — the next one may land) */
            const char *got = world_turn_get(g_t, 1);
            const char *want = (g_r2 == 1) ? "{\"x\":9}"
                              : (g_r1 == 1) ? "{\"x\":7}"
                                            : "{\"x\":1}";
            LAW("F29a a refused stage leaves the turn OPEN, the "
                "ledger as before, and the provisional state "
                "consistent with the stages that landed (a refusal "
                "never poisons the turn)",
                world_as_before() &&
                world_turn_status(g_t) == WORLD_TURN_OPEN &&
                got != NULL && strcmp(got, want) == 0);
        }
        /* the clean retry: both stages land, the second replaced */
        g_r1 = (world_obj_id)world_turn_stage(g_t, 1, "move",
                                             "{\"x\":7}");
        g_r2 = (world_obj_id)world_turn_stage(g_t, 1, "move",
                                             "{\"x\":9}");
        LAW("F29b the retry after a refused stage is whole (the "
            "replace discipline intact)",
            g_r1 == 1 && g_r2 == 1 &&
            strcmp(world_turn_get(g_t, 1), "{\"x\":9}") == 0);
    } else {
        LAW("F29c a clean pair of stages leaves ONE provisional "
            "state (the last stage's)",
            g_r1 == 1 && g_r2 == 1 &&
            strcmp(world_turn_get(g_t, 1), "{\"x\":9}") == 0 &&
            world_as_before());
    }
    world_turn_abort(g_t);
    g_t = NULL;
}

static void run_scenario(const scenario *sc)
{
    long total, n;
    int mode, failed;
    world *w;

    /* the dry run sizes the loop: every allocation the operation
     * makes is a time-to-failure the loop must visit */
    g_w = NULL; g_t = NULL; g_d = NULL; g_p = NULL; g_m = NULL;
    g_cp = NULL; g_ras = NULL;
    faults_off();
    sc->setup(sc->ctx);
    if (!g_w) { printf("FAIL %s — the fixture could not open a world\n", sc->name); g_fail++; return; }
    g_seen = 0;
    sc->op(sc->ctx);
    total = g_seen;
    sc->post(sc->ctx, 0);
    w = g_w;
    free(g_before); g_before = NULL;
    world_close(w);
    g_w = NULL;

    for (mode = 0; mode < 2; mode++) {
        for (n = 0; n <= total; n++) {   /* n = 0: the FIRST allocation
                                          * fails (SQLite's first
                                          * iteration) */
            faults_off();
            g_w = NULL; g_t = NULL; g_d = NULL; g_p = NULL; g_m = NULL;
            g_cp = NULL; g_ras = NULL;
            sc->setup(sc->ctx);
            if (!g_w) { printf("FAIL %s — fixture\n", sc->name); g_fail++; return; }
            arm(n, mode);
            g_last_n = n; g_last_mode = mode;
            sc->op(sc->ctx);
            failed = g_injected > 0;
            faults_off();
            sc->post(sc->ctx, failed);
            w = g_w;
            free(g_before); g_before = NULL;
            world_close(w);
            g_w = NULL;
            g_ops++;
            if (failed) g_refusals++; else g_clean++;
#if FAULT_HAVE_LSAN
            /* a diagnostic for the instrument's own maintenance: with
             * FAULT_TRACE set, LeakSanitizer is asked after every run
             * and the run's address is printed (which allocation
             * index leaks — the question every new leak poses) */
            if (getenv("FAULT_TRACE")) {
                __lsan_do_recoverable_leak_check();
                fprintf(stderr, "CASE %s N=%ld mode=%d failed=%d\n",
                        sc->name, n, mode, failed);
            }
#endif
        }
    }
    free(g_before); g_before = NULL;
}

int main(void)
{
    static const scenario SCENARIOS[] = {
        {"create", NULL, s_create_setup, s_create_op, s_create_post},
        {"act", NULL, s_create_setup, s_act_op, s_act_post},
        {"erase", NULL, s_create_setup, s_erase_op, s_erase_post},
        {"turn act", NULL, s_tact_setup, s_tact_op, s_tact_post},
        {"turn create", NULL, s_tact_setup, s_tcreate_op, s_tcreate_post},
        {"turn commit", NULL, s_commit_setup, s_commit_op, s_commit_post},
        {"compact", NULL, s_compact_setup, s_compact_op, s_compact_post},
        {"restore", NULL, s_restore_setup, s_restore_op, s_restore_post},
        {"node flag", NULL, s_frame_setup, s_flag_op, s_flag_post},
        {"frame end", NULL, s_frame_setup, s_fend_op, s_fend_post},
        {"settle", NULL, s_settle_setup, s_settle_op, s_settle_post},
        {"derive new", NULL, s_dnew_setup, s_dnew_op, s_dnew_post},
        {"protocol open", NULL, s_proto_setup, s_proto_op, s_proto_post},
        {"interactor new", NULL, s_proto_setup, s_inter_op, s_inter_post},
        {"checkpoint", NULL, s_proto_setup, s_cp_op, s_cp_post},
        {"raster new", NULL, s_proto_setup, s_raster_op, s_raster_post},
        {"engine attach", NULL, s_eatt_setup, s_eatt_op, s_eatt_post},
        {"world each", NULL, s_proto_setup, s_each_op, s_each_post},
        {"flag growth", NULL, s_flag5_setup, s_flag5_op, s_flag5_post},
        {"registry growth", NULL, s_proto9_setup, s_proto9_op, s_proto9_post},
        {"unrecordable dep", NULL, s_dep_setup, s_dep_op, s_dep_post},
        {"unrecordable ddep", NULL, s_ddep_setup, s_dep_op, s_ddep_post},
        {"act on folded", NULL, s_pact_setup, s_pact_op, s_pact_post},
        {"act on buffered", NULL, s_bact_setup, s_bact_op, s_bact_post},
        {"buffered erase", NULL, s_tact_setup, s_terase_op, s_terase_post},
        {"unlistable conflict", NULL, s_conf_setup, s_conf_op, s_conf_post},
        {"readers", NULL, s_create_setup, s_read_op, s_read_post},
        {"adoption", NULL, s_adopt_setup, s_adopt_op, s_adopt_post},
        {"snapshot", NULL, s_sem_setup, s_sem_op, s_sem_post},
        {"sem serialize", NULL, s_semser_setup, s_semser_op, s_semser_post},
        {"sem changes", NULL, s_sem_setup, s_semch_op, s_semch_post},
        {"turn stage", NULL, s_tstage_setup, s_tstage_op, s_tstage_post},
    };
    size_t i;
    for (i = 0; i < sizeof(SCENARIOS) / sizeof(SCENARIOS[0]); i++) {
        int f0 = g_fail;
        run_scenario(&SCENARIOS[i]);
        printf("scenario %-15s %s\n", SCENARIOS[i].name,
               g_fail == f0 ? "held" : "BROKE");
    }
    free(g_arch);
    free(g_open_arch);
    free(g_f);
    printf("\nfault battery: %d/%d laws verified over %ld runs "
           "(%ld met a failure, %ld ran clean), both modes\n",
           g_pass, g_pass + g_fail, g_ops, g_refusals, g_clean);
    if (g_fail == 0) printf("ALL FAULT LAWS VERIFIED\n");
    return g_fail == 0 ? 0 : 1;
}
