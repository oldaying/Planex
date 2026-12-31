/*
 * fuzz_world.c — the world kernel's fuzz harness (ADR-0101): the
 * dual-driver campaign ADR-0090 templated, repointed at the only
 * kernel the tree has. ADR-0090's own deferral note named this
 * leg ("fuzz the tape kernel next — the kernel's input surface is
 * the API (append/fold/compact sequences)"); with the legacy tree
 * retired, the world kernel IS that surface, and the campaign's
 * honest claim is conjunction coverage: the battery pins each law
 * in isolation, the campaign pins the CONJUNCTION under arbitrary
 * interleavings (undo mid-protocol, compact between frames,
 * dispatch after truncation, render after fold).
 *
 * Dual driver (ADR-0090's shape, kept):
 *   - LLVMFuzzerTestOneInput: the libFuzzer entry (clang
 *     -fsanitize=fuzzer,address,undefined — the compiler-campaign
 *     leg);
 *   - the standalone main: a bounded splitmix64 walk (gcc; seed +
 *     iteration budget — the local and nightly leg). Same
 *     harness_one core; every leg runs everywhere gcc runs.
 *
 * The twin discipline: every op is drawn ONCE from the PRNG and
 * applied to TWO worlds opened with the same name — the twin is
 * the determinism oracle (I5): two identical call scripts must
 * produce byte-identical dumps at every step, whatever the ops
 * did. Ops include deliberately invalid justifications (the gate
 * must reject both twins identically) and unparseable colors (the
 * raster's declared-defaults law).
 *
 * Invariants (checked after EVERY operation):
 *   I1 no-crash — the sanitizers are the oracle (the nightly
 *      builds the standalone with ASan+UBSan);
 *   I2 cursor discipline — floor <= cursor <= head, len == cursor,
 *      can_undo == (cursor > floor), can_redo == (cursor < head);
 *   I3 at-bounds — at(0)/at(cursor+1)/at(head+1) NULL, at(1..cursor)
 *      non-NULL, at(s <= floor) is the epoch when floor > 0;
 *   I4 fold-count — the fold visits exactly (floor>0 ? 1 : 0) +
 *      (cursor - floor) records;
 *   I5 determinism — dump twice, byte-identical; the twin session
 *      byte-identical at every checkpoint;
 *   I6 why-chains — every chain element in [1..cursor], the chain
 *      strictly decreases (justifications are backward-only);
 *   I7 the raster — the twin sessions render identical pixels;
 *   I8 the round-trip (ADR-0103) — every state the vocabulary can
 *      reach restores into a fresh session and re-dumps
 *      byte-identically: the stitched archive (all segments the
 *      compactions handed out, in order, plus the current dump's
 *      live tail) IS the session's whole visible history.
 *   I9 the handle lens (ADR-0109) — every protocol op through a
 *      live HANDLE (open/complete/cancel/is_open) agrees across
 *      the twins on accept AND reject: the handle stores nothing,
 *      so two identical scripts cannot make two lenses disagree —
 *      the vocabulary ADR-0101 deferred, now drawn like any other
 *      op (the pool keeps completed handles: a closure through a
 *      closed lens and a fold-past-a-folded-promise are states the
 *      campaign owes).
 *   I10 the turn (ADR-0114, K2) — while a turn is open its state
 *      and status twin-agree after EVERY op; a buffered create's
 *      minted id twin-agrees (the mint is deterministic even when
 *      the id will be spent by an abort); abort leaves the ledger
 *      byte-identical (dump before == dump after); the raw gate's
 *      world.* kinds feed the fold's parser hand-forged payloads
 *      (absurd ids, truncations, non-JSON) — the world must fold
 *      them without crashing and stay twin-deterministic. Since
 *      ADR-0121 the turn also buffers ERASES — the face the coverage
 *      ledger found unwalked — and they twin-agree like any act
 *      (the ledger still does not move before commit).
 *   I11 the settlement (ADR-0114, K3) — settle twin-agrees on the
 *      count evaluated and on the derive's value; right after a
 *      settle the derive is clean on both twins. The registered
 *      derive ("total") tracks the membership and the x fields,
 *      so create/act/erase and the turn's BUFFERED acts all move
 *      it: the presented world, mid-gesture, is a state the
 *      campaign owes.
 *   I12 the derive chain (ADR-0120) — a second derive reads the
 *      first through the tracked reader (the dependency is the
 *      target's VALUE stamp): the chain's value twin-agrees,
 *      composes (plus-one over the base), and is clean right
 *      after settle — the derived-on-derived topology the battery
 *      pins in isolation, now drawn under the twin oracle.
 *   I13 the semantics channel (ADR-0123) — the snapshot is a pure
 *     projection: twins answer byte-identical snapshots, and the
 *     change stream's counts equal the readout's accounts (checked
 *     in the op; the snapshot allocates, so it is op-shaped, not
 *     every-iteration).
 *   I14 the staged write (ADR-0124, K2) — a re-stage REPLACES the
 *     earlier stage (the provisional state is the last stage's),
 *     the ledger stands still while the turn is open, and the
 *     committed composition lands as exactly one act.
 *   I15 the text positions (ADR-0126, L5) — the cluster walks on
 *     PRNG bytes (invalid UTF-8 included): monotone, terminating
 *     within len+1 steps, every arrival a boundary; and the twins'
 *     own presented text (a semantics row) walks to the identical
 *     chain — the positions are pure functions, so identical bytes
 *     answering differently would be nondeterminism.
 *   I16 the text engine (ADR-0127, L5) — the twins render
 *     identical pixels with the same engine attached (a glyph is
 *     a function of the contract's bytes, so a divergence would be
 *     nondeterminism in the compositing), a refusing engine
 *     renders the built-in face's pixels, and detach leaves no
 *     residue.
 *
 * Not in tests/MANIFEST by design (ADR-0090's rule): the manifest
 * is the per-push assertion battery; the campaign is a nightly
 * trend gate. Build: make fuzz_world [ITERS=n] [SEED=n].
 */
#include "planex/world.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ================= the deterministic PRNG (splitmix64) ==========
 * No libc rand: the campaign is reproducible byte-for-byte on
 * every platform (the battery's master-law discipline). */
static unsigned long long sm64(unsigned long long *s)
{
    unsigned long long z = (*s += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static unsigned long long pick(unsigned long long *s,
                               unsigned long long n)
{
    return n ? sm64(s) % n : 0;
}

/* ================= the op vocabulary ============================ */

static const char *const KINDS[] = {
    "count.inc", "note", "act.command", "behavior.commit",
    "press.begin", "press.commit", "protocol.open",
    "protocol.complete", "protocol.cancel", "present.frame",
    /* the fold's own kinds, committed RAW: the parser meets
     * hand-forged payloads (I10) — the mint is never consulted
     * on this path, exactly the app-misuse the fold must survive */
    "world.create", "world.act", "world.erase",
};
#define NKINDS ((int)(sizeof(KINDS) / sizeof(KINDS[0])))

static const char *const TEXTS[] = {
    "count = 0", "+1", "-1", "OK", "OVERLONG", "the world raster",
    "a", "", "x\ny", "b1", "b2",
    /* ADR-0111: the composite face's inputs — synthesized accents,
     * a standalone letter, and invalid sequences; the twin render
     * (I7) holds the decoder and the synthesis to determinism */
    "caf\xc3\xa9 \xc3\x9f na\xc3\xafve",
    "bad \x80\xc3 bytes",
};
#define NTEXTS ((int)(sizeof(TEXTS) / sizeof(TEXTS[0])))

static const char *const COLORS[] = {
    "#F4F1EA", "#2E5E4E", "#8C3B2E", "#FFFFFF", "#000000",
    "red", "#123", "#1234567",
};
#define NCOLORS ((int)(sizeof(COLORS) / sizeof(COLORS[0])))

static const world_transition PRESS_TABLE[] = {
    { "press",   "idle",    "press.begin",  "pressed" },
    { "release", "pressed", "press.commit", "idle"    },
};

/* ================= the world session's fixtures (ADR-0114) ========
 * The same rect vocabulary the battery pins: affordance is a
 * function of the CURRENT fields (locked hides move/lock, shows
 * unlock), and one derive ("total") tracks the membership and the
 * x fields — the settle op (I11) reads it, the turn's buffered
 * acts move it. */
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
/* K5 (ADR-0117): the type's form — text from the x field at the
 * revision; the frame op binds object nodes, and the serialized
 * tree (the frame entry's payload) is what the twins' I5 compares */
static void present_rect(void *ctx, world_obj_id id, const char *type,
                         const char *fields_json, world_node *into)
{
    char text[32];
    (void)ctx; (void)id; (void)type;
    snprintf(text, sizeof(text), "x=%g", json_num(fields_json, "x"));
    world_node_text(into, text);
}
static const world_type_def rect_def = {"rect", rect_verbs, present_rect,
                                        NULL};

static double d_total(void *ctx, world_read *r)
{
    world_obj_id ids[32];
    size_t n = world_read_each(r, ids, 32), i;
    double sum = 0.0;
    (void)ctx;
    for (i = 0; i < n && i < 32; i++) {
        const char *f = world_read_fields(r, ids[i]);
        if (f) sum += json_num(f, "x");  /* extract NOW: a read's
                                          * borrow ends at the
                                          * reader's NEXT call */
    }
    return sum;
}

/* ADR-0120: the chain — a derive reading ANOTHER derive through
 * the tracked reader (world_read_derive ensures the dependency
 * first, then the value; the dependency is recorded as the target
 * derive's VALUE stamp, so an unchanged total propagates nothing
 * — the early cutoff rides the chain). The topology the battery
 * pins in isolation; the campaign now draws it. */
static double d_total_plus(void *ctx, world_read *r)
{
    double base = world_read_derive(r, "total");
    (void)ctx;
    return base + 1.0;
}

/* ================= the invariant checker ======================== */

static int g_fail = 0;

#define CHECK(cond, msg) do {                                        \
    if (!(cond)) {                                                   \
        fprintf(stderr, "FUZZ FAIL: %s\n", msg);                     \
        g_fail++;                                                    \
    }                                                                \
} while (0)

typedef struct { int n; } count_acc;

static void count_records(void *acc, const world_entry *e)
{
    (void)e;
    ((count_acc *)acc)->n++;
}

static void check_invariants(world *x, world *y)
{
    world_seq floor = world_floor(x), cur = (world_seq)world_len(x);
    world_seq head = world_head(x);
    world_seq s;
    count_acc ca = { 0 };

    /* I2 cursor discipline. world_head() is cursor-bounded BY
     * DESIGN (the header's contract: the invisible physical tail
     * is reachable only by redo, never by query) — so the head
     * clause is can_redo's, and the physical head is not asserted
     * (it has no public face; the redo twin-agreement covers it). */
    CHECK(floor <= cur, "I2 floor <= cursor");
    CHECK(head == cur, "I2 head is cursor-bounded by contract");
    CHECK((size_t)cur == world_len(x), "I2 len == cursor");
    CHECK(world_can_undo(x) == (cur > floor), "I2 can_undo");
    CHECK(world_can_redo(x) == world_can_redo(y), "I2 twin can_redo");
    CHECK(floor == world_floor(y), "I2 twin floor agrees");

    /* I3 at-bounds */
    CHECK(world_at(x, 0) == NULL, "I3 at(0) NULL");
    CHECK(world_at(x, head + 1) == NULL, "I3 at(head+1) NULL");
    CHECK(world_at(x, cur + 1) == NULL, "I3 at(cursor+1) NULL");
    for (s = 1; s <= cur; s++) {
        const world_entry *e = world_at(x, s);
        CHECK(e != NULL, "I3 at(s) non-NULL in [1..cursor]");
        if (e && floor > 0 && s <= floor)
            CHECK(strcmp(e->kind, "world.epoch") == 0,
                  "I3 folded seq answers as the epoch");
    }

    /* I4 fold-count */
    world_fold(x, count_records, &ca);
    CHECK(ca.n == (int)((floor > 0 ? 1 : 0) + (size_t)(cur - floor)),
          "I4 fold visits epoch-once + live window");

    /* I5 determinism: dump twice + the twin session */
    {
        const char *d1 = world_dump(x);
        const char *d2 = world_dump(x);
        const char *dy = world_dump(y);
        CHECK(strcmp(d1, d2) == 0, "I5 dump stable across calls");
        CHECK(strcmp(d1, dy) == 0, "I5 twin dumps byte-identical");
    }

    /* I6 why-chains strictly decrease and stay visible */
    for (s = 1; s <= cur && s <= 64; s += (cur > 64 ? 7 : 1)) {
        world_seq chain[8];
        size_t d = world_why(x, s, chain, 8), i;
        for (i = 0; i < d; i++) {
            CHECK(chain[i] >= 1 && chain[i] <= cur,
                  "I6 chain element visible");
            if (i) CHECK(chain[i] < chain[i - 1],
                         "I6 chain strictly decreases");
        }
    }
}

/* I7: the pixel channel on the twin sessions (+ the region law,
 * ADR-0106: a region render of x must equal the full render inside
 * the region and leave a fresh raster's default outside it) */
/* the campaign's engines (I16): two 2x1 glyphs per run at alpha 137,
 * advances 72 (26.6 with a fraction — the carry rides), and the
 * refusing engine (its render IS the built-in face's) */
static world_font fz_font(void *ctx, const char *u, size_t l)
{
    (void)ctx; (void)u; (void)l;
    return (world_font)"fz";
}
static int fz_shape(void *ctx, world_font f, int s26, const char *u,
                    size_t l, world_glyph *o, size_t mx, size_t *n,
                    size_t *cs)
{
    (void)ctx; (void)f; (void)s26; (void)u; (void)mx;
    *n = 2;
    *cs = l;
    o[0].glyph = NULL; o[0].x_26_6 = 0; o[0].y_26_6 = 0;
    o[0].w = 2; o[0].h = 1; o[0].adv_26_6 = 72;
    o[1].glyph = NULL; o[1].x_26_6 = 26; o[1].y_26_6 = 13;
    o[1].w = 2; o[1].h = 1; o[1].adv_26_6 = 72;
    return 0;
}
static int fz_rasterize(void *ctx, world_font f, void *g, int s26,
                        int x, int y, unsigned char *a8, int w, int h,
                        int st)
{
    int i, j;
    (void)ctx; (void)f; (void)g; (void)s26; (void)x; (void)y;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            a8[(size_t)j * (size_t)st + (size_t)i] = 137;
    return 0;
}
static int fz_refuse(void *ctx, world_font f, int s26, const char *u,
                      size_t l, world_glyph *o, size_t mx, size_t *n,
                      size_t *cs)
{
    (void)ctx; (void)f; (void)s26; (void)u; (void)l; (void)o; (void)mx;
    *n = 0;
    *cs = 0;
    return -1;
}
static const world_text_engine k_fz_eng = {
    NULL, fz_font, fz_shape, NULL, fz_rasterize
};
static const world_text_engine k_fz_refuse = {
    NULL, fz_font, fz_refuse, NULL, fz_rasterize
};

static void check_raster(world *x, world *y)
{
    world_raster *r1 = world_raster_new(48, 32);
    world_raster *r2 = world_raster_new(48, 32);
    world_raster *r3 = world_raster_new(48, 32);
    int i, same = 1, rsame = 1;
    if (!r1 || !r2 || !r3) {
        world_raster_free(r1);
        world_raster_free(r2);
        world_raster_free(r3);
        return;
    }
    world_raster_render(x, r1);
    world_raster_render(y, r2);
    for (i = 0; i < 48 * 32; i++) {
        int px = i % 48, py = i / 48;
        if (world_raster_pixel(r1, px, py) !=
            world_raster_pixel(r2, px, py)) { same = 0; break; }
    }
    CHECK(same, "I7 twin rasters identical");
    /* ADR-0125: the channel at an EXPLICIT scale under the twin
     * oracle — the twins render identical DEVICE pixels at 2/1
     * and at 3/2 (the fractional case), and the region law holds
     * in device pixels at scale */
    {
        world_raster *sx = world_raster_new_scaled(96, 64, 2, 1);
        world_raster *sy = world_raster_new_scaled(96, 64, 2, 1);
        world_raster *sf = world_raster_new_scaled(96, 64, 3, 2);
        world_raster *sg = world_raster_new_scaled(96, 64, 3, 2);
        int sc = 1, fc = 1;
        if (sx && sy && sf && sg) {
            world_raster_render(x, sx);
            world_raster_render(y, sy);
            for (i = 0; i < 96 * 64; i++) {
                int px = i % 96, py = i / 96;
                if (world_raster_pixel(sx, px, py) !=
                    world_raster_pixel(sy, px, py)) { sc = 0; break; }
            }
            CHECK(sc, "I7 twin scaled rasters identical (2/1)");
            world_raster_render(x, sf);
            world_raster_render(y, sg);
            for (i = 0; i < 96 * 64; i++) {
                int px = i % 96, py = i / 96;
                if (world_raster_pixel(sf, px, py) !=
                    world_raster_pixel(sg, px, py)) { fc = 0; break; }
            }
            CHECK(fc, "I7 twin scaled rasters identical (3/2)");
        }
        world_raster_free(sx);
        world_raster_free(sy);
        world_raster_free(sf);
        world_raster_free(sg);
    }
    /* the region law: a fixed interior region of x */
    world_raster_render_region(x, r3, 8, 6, 24, 16);
    for (i = 0; i < 48 * 32; i++) {
        int px = i % 48, py = i / 48;
        int inside = px >= 8 && px < 32 && py >= 6 && py < 22;
        if (inside) {
            if (world_raster_pixel(r1, px, py) !=
                world_raster_pixel(r3, px, py)) { rsame = 0; break; }
        } else if (world_raster_pixel(r3, px, py) != 0x00FFFFFFu) {
            rsame = 0;
            break;
        }
    }
    CHECK(rsame, "I7 the region law holds under random frames");
    /* I16 (ADR-0127): the text engine under the twin oracle — the
     * twins render identical pixels with the SAME engine attached,
     * a refusing engine renders the built-in face's pixels (the
     * no-engine render r1 already holds), and detach leaves no
     * residue (byte-identical to r1 again) */
    {
        world_raster *ex = world_raster_new(48, 32);
        world_raster *ey = world_raster_new(48, 32);
        if (ex && ey &&
            world_raster_set_engine(ex, &k_fz_eng) == 0 &&
            world_raster_set_engine(ey, &k_fz_eng) == 0) {
            int esame = 1, bsame = 1, dsame = 1;
            world_raster_render(x, ex);
            world_raster_render(y, ey);
            for (i = 0; i < 48 * 32; i++) {
                int px = i % 48, py = i / 48;
                if (world_raster_pixel(ex, px, py) !=
                    world_raster_pixel(ey, px, py)) { esame = 0; break; }
            }
            CHECK(esame, "I16 twin engine renders are identical");
            world_raster_set_engine(ex, NULL);
            (void)world_raster_set_engine(ex, &k_fz_refuse);
            world_raster_render(x, ex);
            for (i = 0; i < 48 * 32; i++) {
                int px = i % 48, py = i / 48;
                if (world_raster_pixel(ex, px, py) !=
                    world_raster_pixel(r1, px, py)) { bsame = 0; break; }
            }
            CHECK(bsame, "I16 a refusing engine renders the built-in "
                         "face's pixels");
            world_raster_set_engine(ex, NULL);
            world_raster_render(x, ex);
            for (i = 0; i < 48 * 32; i++) {
                int px = i % 48, py = i / 48;
                if (world_raster_pixel(ex, px, py) !=
                    world_raster_pixel(r1, px, py)) { dsame = 0; break; }
            }
            CHECK(dsame, "I16 detach leaves no residue (byte-identical "
                         "to the built-in face's render)");
        }
        world_raster_free(ex);
        world_raster_free(ey);
    }
    world_raster_free(r1);
    world_raster_free(r2);
    world_raster_free(r3);
}

/* ================= one op, applied to both twins =================
 * Every parameter is drawn ONCE, then handed to both twins: the
 * twin sees the SAME script (that is the oracle), including the
 * invalid ones (a rejection must be identical too). acc/acc_len
 * accumulate x's archive segments in order — the round-trip op's
 * stitching material (I8). */

/* the handle pool (ADR-0109): up to POOL live lenses per twin,
 * opened by op 14, closed by op 15, probed after every touch.
 * Completed/folded handles STAY (a closed lens's refusals and a
 * folded promise's epoch answers are states worth reaching). */
#define POOL 4

static void apply_op(world *x, world *y, world_interactor *mx,
                     world_interactor *my, unsigned long long *seed,
                     char **acc, size_t *acc_len,
                     world_protocol *px[POOL], world_protocol *py[POOL],
                     world_turn **tx, world_turn **ty,
                     world_obj_id *max_id)
{
    unsigned long long op = pick(seed, 24);
    switch (op) {
    case 0: case 1: case 2: {          /* commit; sometimes with a
                                        * random (possibly invalid)
                                        * justification */
        char payload[64];
        const char *kind = KINDS[pick(seed, NKINDS)];
        world_seq just = 0;
        int njust = 0;
        int actor = (int)pick(seed, 2);
        if (strncmp(kind, "world.", 6) == 0) {
            /* the raw gate feeding the fold's parser (I10): valid
             * shapes with absurd ids, truncations, non-JSON — the
             * world must fold whatever the ledger holds, and the
             * twins must fold it identically */
            static const char *const WP[] = {
                "{\"id\":1,\"type\":\"rect\",\"fields\":{\"x\":3}}",
                "{\"id\":0,\"type\":\"rect\",\"fields\":{}}",
                "{\"id\":-9,\"verb\":\"move\",\"fields\":{\"x\":1}}",
                "{\"id\":999999}",
                "not json",
                "{\"id\":",
                "{\"fields\":{}}",
                "{}",
            };
            if (pick(seed, 2))
                snprintf(payload, sizeof(payload), "%s",
                         WP[pick(seed, 8)]);
            else
                snprintf(payload, sizeof(payload),
                         "{\"id\":%llu,\"fields\":{\"x\":%llu}}",
                         pick(seed, 40), pick(seed, 100));
        } else {
            snprintf(payload, sizeof(payload), "{\"n\":%llu}",
                     pick(seed, 100));
        }
        if (pick(seed, 2)) {
            just = (world_seq)(1 + pick(seed,
                    (unsigned long long)world_len(x) + 4));
            njust = 1;                  /* may cite the invisible:
                                          * both twins must reject */
        }
        {
            world_seq sx = world_commit(x, kind, payload,
                                      njust ? &just : NULL, njust,
                                      (world_actor)actor, NULL);
            world_seq sy = world_commit(y, kind, payload,
                                      njust ? &just : NULL, njust,
                                      (world_actor)actor, NULL);
            CHECK(sx == sy, "twin commits agree (accept or reject)");
        }
        break;
    }
    case 3: {
        world_seq ux = world_undo(x), uy = world_undo(y);
        CHECK(ux == uy, "twin undos agree");
        break;
    }
    case 4: {
        world_seq rx = world_redo(x), ry = world_redo(y);
        CHECK(rx == ry, "twin redos agree");
        break;
    }
    case 5: case 6: {                   /* a random frame on both */
        world_node *rx = world_frame_begin(x);
        world_node *ry = world_frame_begin(y);
        int kids = (int)pick(seed, 4), k;
        for (k = 0; k < kids; k++) {
            const char *nm = TEXTS[pick(seed, NTEXTS)];
            const char *tx = TEXTS[pick(seed, NTEXTS)];
            world_node *cx = world_node_child(rx, "label", nm);
            world_node *cy = world_node_child(ry, "label", nm);
            world_node_text(cx, tx);
            world_node_text(cy, tx);
            if (pick(seed, 2)) {
                double x0 = (double)pick(seed, 60);
                double y0 = (double)pick(seed, 40);
                double w = 1.0 + (double)pick(seed, 30);
                double h = 1.0 + (double)pick(seed, 24);
                world_node_rect(cx, x0, y0, w, h);
                world_node_rect(cy, x0, y0, w, h);
            }
            if (pick(seed, 2)) {
                const char *c = COLORS[pick(seed, NCOLORS)];
                world_node_flag(cx, "bg", c);
                world_node_flag(cy, "bg", c);
            }
        }
        {
            world_seq fx, fy;
            if (*max_id > 0 && pick(seed, 2)) {
                /* K5 (ADR-0117): object nodes — the projection is
                 * drawn under the twin oracle (the serialized tree
                 * rides the frame entry's payload; I5 compares it) */
                world_obj_id oid = (world_obj_id)(1 + pick(seed,
                        (unsigned long long)*max_id));
                (void)world_node_object(rx, oid);
                (void)world_node_object(ry, oid);
            }
            fx = world_frame_end(x);
            fy = world_frame_end(y);
            CHECK(fx == fy, "twin frames agree");
        }
        break;
    }
    case 7: {                            /* compaction, random window
                                          * and checkpoint; the handed-
                                          * out segment accumulates
                                          * into the stitch material */
        size_t keep = (size_t)pick(seed,
                (unsigned long long)world_len(x) + 2);
        const char *cp = pick(seed, 2) ? "{\"count\":9}" : NULL;
        char *ax = NULL, *ay = NULL;
        world_seq fx = world_compact(x, keep, cp, &ax);
        world_seq fy = world_compact(y, keep, cp, &ay);
        CHECK(fx == fy, "twin compactions agree");
        if (fx > 0) {
            CHECK(world_floor(x) == fx, "compact returns the floor");
            CHECK(world_at(x, fx) != NULL &&
                  strcmp(world_at(x, fx)->kind, "world.epoch") == 0,
                  "the floor answers as the epoch");
            if (ax) {                /* the segment joins the stitch */
                size_t al = *acc_len, sl = strlen(ax);
                char *na = (char *)realloc(*acc, al + sl + 1);
                CHECK(na != NULL, "accumulator grows");
                if (na) {
                    memcpy(na + al, ax, sl + 1);
                    *acc = na;
                    *acc_len = al + sl;
                }
            }
        }
        free(ax);
        free(ay);
        break;
    }
    case 8: {                            /* dispatch through the
                                          * mounted machine */
        static const char *const EVS[] = { "press", "release", "x" };
        const char *ev = EVS[pick(seed, 3)];
        world_seq sx = world_dispatch(x, mx, ev, "/fuzz/b1");
        world_seq sy = world_dispatch(y, my, ev, "/fuzz/b1");
        CHECK(sx == sy, "twin dispatches agree");
        break;
    }
    case 9: {                            /* a typed command */
        double px = (double)pick(seed, 48);
        double py = (double)pick(seed, 32);
        world_seq sx = world_command(x, "/fuzz/b1", "activate", px, py);
        world_seq sy = world_command(y, "/fuzz/b1", "activate", px, py);
        CHECK(sx == sy, "twin commands agree");
        break;
    }
    case 10: {                           /* a behavior's commit */
        world_seq sx = world_commit(x, "behavior.commit",
                                  "{\"name\":\"w\"}", NULL, 0,
                                  WORLD_MACHINE, NULL);
        world_seq sy = world_commit(y, "behavior.commit",
                                  "{\"name\":\"w\"}", NULL, 0,
                                  WORLD_MACHINE, NULL);
        CHECK(sx == sy, "twin behavior commits agree");
        break;
    }
    case 11:                             /* a protocol step (the
                                          * kernel treats kinds as
                                          * opaque text; the guard
                                          * paths get exercised by
                                          * compaction attempts) */
        (void)world_commit(x, "protocol.open",
                          "{\"name\":\"p\"}", NULL, 0,
                          WORLD_MACHINE, NULL);
        (void)world_commit(y, "protocol.open",
                          "{\"name\":\"p\"}", NULL, 0,
                          WORLD_MACHINE, NULL);
        break;
    case 12: {                           /* the round-trip oracle
                                          * (ADR-0103): whatever the
                                          * interleavings produced,
                                          * the stitched archive
                                          * must rebuild it exactly */
        const char *dx = world_dump(x);
        world_seq floor = world_floor(x);
        char *text;
        world *scratch;
        long n;
        if (floor > 0) {
            /* stitch: accumulated segments + the dump's live tail
             * (everything after the epoch's line) */
            const char *tail = strchr(dx, '\n');
            size_t tl = tail ? strlen(++tail) : 0;
            text = (char *)malloc(*acc_len + tl + 1);
            CHECK(text != NULL, "stitch allocates");
            if (!text) break;
            if (*acc_len) memcpy(text, *acc, *acc_len);
            if (tl) memcpy(text + *acc_len, tail, tl + 1);
            else    text[*acc_len] = '\0';
        } else {
            text = (char *)malloc(strlen(dx) + 1);
            CHECK(text != NULL, "round-trip allocates");
            if (!text) break;
            strcpy(text, dx);
        }
        scratch = world_open("fuzz");
        n = world_restore(scratch, text);
        CHECK(n == (long)world_len(x),
              "I8 restores exactly the visible prefix");
        CHECK(n > 0 ? strcmp(world_dump(scratch), text) == 0 : 1,
              "I8 dump . restore = identity");
        world_close(scratch);
        free(text);
        break;
    }
    case 13: {                           /* adoption (ADR-0105): a
                                          * random seq — mostly
                                          * invalid (wrong kind,
                                          * invisible, folded),
                                          * sometimes a real
                                          * protocol.open the
                                          * vocabulary committed;
                                          * the twins must agree
                                          * on accept AND reject */
        world_seq s = (world_seq)(1 + pick(seed,
                (unsigned long long)world_len(x) + 3));
        world_protocol *ax = world_protocol_adopt(x, s);
        world_protocol *ay = world_protocol_adopt(y, s);
        CHECK((ax == NULL) == (ay == NULL),
              "twin adoptions agree (accept or reject)");
        /* one live probe through the lens, then the same answers:
        * is_open is a fold, the twins hold the same fold */
        CHECK(world_protocol_is_open(ax) == world_protocol_is_open(ay),
              "twin adopted lenses agree on is_open");
        break;
    }
    case 14: {                           /* a promise opened through
                                          * a LIVE HANDLE (ADR-0109):
                                          * registration, the entry,
                                          * and the lens's openness
                                          * must all twin-agree */
        static const char *const NAMES[] = { "save", "fetch", "hold" };
        const char *nm = NAMES[pick(seed, 3)];
        int slot = (int)pick(seed, POOL), k;
        world_protocol *ax = NULL, *ay = NULL;
        if (px[slot] != NULL) break;      /* the pool slot is taken:
                                           * an op spent, a state
                                           * kept — the campaign does
                                           * not force progress */
        ax = world_protocol_open(x, nm, "fuzz");
        ay = world_protocol_open(y, nm, "fuzz");
        CHECK((ax == NULL) == (ay == NULL),
              "twin handle opens agree");
        if (ax && ay) {
            px[slot] = ax;
            py[slot] = ay;
            CHECK(world_protocol_is_open(ax),
                  "the fresh lens answers open");
            CHECK(world_protocol_is_open(ax) ==
                  world_protocol_is_open(ay),
                  "twin fresh lenses agree on is_open");
        }
        (void)k;
        break;
    }
    case 15: {                           /* a closure (or a refused
                                          * one) through a random
                                          * pool lens, then the
                                          * probe: complete/cancel on
                                          * a closed or folded handle,
                                          * and is_open after undo or
                                          * fold, are exactly the
                                          * states the deferred
                                          * vocabulary owed */
        static const char *const PAY[] = { "{}", "{\"ok\":1}", "x" };
        int slot = (int)pick(seed, POOL);
        int complete = (int)pick(seed, 2);
        const char *pay = PAY[pick(seed, 3)];
        world_protocol *ax = px[slot], *ay = py[slot];
        if (!ax || !ay) break;            /* empty slot: a no-op draw */
        if (complete) {
            world_seq sx = world_protocol_complete(ax, pay);
            world_seq sy = world_protocol_complete(ay, pay);
            CHECK(sx == sy,
                  "twin completes agree (accept or refuse)");
        } else {
            world_seq sx = world_protocol_cancel(ax, pay);
            world_seq sy = world_protocol_cancel(ay, pay);
            CHECK(sx == sy,
                  "twin cancels agree (accept or refuse)");
        }
        CHECK(world_protocol_is_open(ax) == world_protocol_is_open(ay),
              "twin lenses agree on is_open after the touch");
        break;
    }
    case 16: {                           /* K1: create — the mint is
                                          * the identity authority;
                                          * "blob" is unregistered
                                          * (the refusal path) */
        const char *type = pick(seed, 8) ? "rect" : "blob";
        char fields[48];
        world_obj_id ix, iy;
        world_actor who = (world_actor)pick(seed, 2);
        if (pick(seed, 4))
            snprintf(fields, sizeof(fields),
                     "{\"x\":%llu,\"y\":1,\"locked\":true}",
                     pick(seed, 100));
        else
            snprintf(fields, sizeof(fields),
                     "{\"x\":%llu,\"y\":1}", pick(seed, 100));
        ix = world_create(x, type, fields, who);
        iy = world_create(y, type, fields, who);
        CHECK(ix == iy, "twin mints agree (the mint is deterministic)");
        CHECK((ix > 0) == (iy > 0), "twin creates agree (accept/refuse)");
        if (ix > *max_id) *max_id = ix;
        break;
    }
    case 17: {                           /* K1/K4: act — the verb may
                                          * be unafforded or the id
                                          * absent; refusals twin-agree */
        static const char *const VERBS[] = {
            "move", "lock", "unlock", "teleport" };
        char fields[48];
        world_obj_id id = (world_obj_id)pick(seed,
                (unsigned long long)*max_id + 4);
        const char *verb = VERBS[pick(seed, 4)];
        world_actor who = (world_actor)pick(seed, 2);
        world_seq sx, sy;
        if (strcmp(verb, "lock") == 0)
            snprintf(fields, sizeof(fields),
                     "{\"x\":%llu,\"locked\":true}", pick(seed, 100));
        else
            snprintf(fields, sizeof(fields), "{\"x\":%llu}",
                     pick(seed, 100));
        sx = world_act(x, id, verb, fields, who);
        sy = world_act(y, id, verb, fields, who);
        CHECK(sx == sy, "twin world acts agree (accept or refuse)");
        break;
    }
    case 18: {                           /* K1: erase — the built-in
                                           * verb, afforded iff present */
        world_obj_id id = (world_obj_id)pick(seed,
                (unsigned long long)*max_id + 4);
        world_actor who = (world_actor)pick(seed, 2);
        world_seq sx = world_erase(x, id, who);
        world_seq sy = world_erase(y, id, who);
        CHECK(sx == sy, "twin erases agree");
        break;
    }
    case 19: {                           /* K2: the turn — the gesture
                                          * as a transaction, OPEN
                                          * ACROSS OPS (machine acts
                                          * may cross its base: the
                                          * stale-read refusal is a
                                          * state the campaign owes).
                                          * Every result twin-agrees;
                                          * abort leaves the ledger
                                          * byte-identical (I10) */
        if (*tx == NULL) {
            world_actor who = (world_actor)pick(seed, 2);
            *tx = world_turn_open(x, who);
            *ty = world_turn_open(y, who);
            CHECK((*tx != NULL) == (*ty != NULL),
                  "twin turn opens agree");
            if (!*tx || !*ty) { *tx = *ty = NULL; break; }
        }
        {
            unsigned sub = (unsigned)pick(seed, 10);
            if (sub == 0 || sub == 1) {      /* buffer an act: the
                                              * ledger does not move */
                static const char *const VERBS[] = {
                    "move", "lock", "unlock" };
                char fields[48];
                world_obj_id id = (world_obj_id)pick(seed,
                        (unsigned long long)*max_id + 4);
                const char *verb = VERBS[pick(seed, 3)];
                int bx, by;
                snprintf(fields, sizeof(fields), "{\"x\":%llu}",
                         pick(seed, 100));
                bx = world_turn_act(*tx, id, verb, fields);
                by = world_turn_act(*ty, id, verb, fields);
                CHECK(bx == by, "twin buffered acts agree");
            } else if (sub == 2) {           /* a buffered create: the
                                              * id mints at buffer time
                                              * and is spent even on
                                              * abort (K1's law) */
                world_obj_id ix = world_turn_create(*tx, "rect",
                                                    "{\"x\":7}");
                world_obj_id iy = world_turn_create(*ty, "rect",
                                                    "{\"x\":7}");
                CHECK(ix == iy, "twin buffered mints agree");
                if (ix > *max_id) *max_id = ix;
            } else if (sub == 3) {           /* a read: enters the
                                              * read-set commit must
                                              * prove unchanged */
                world_obj_id id = (world_obj_id)pick(seed,
                        (unsigned long long)*max_id + 4);
                const char *fx = world_turn_read(*tx, id);
                const char *fy = world_turn_read(*ty, id);
                CHECK((fx == NULL) == (fy == NULL),
                      "twin turn reads agree");
            } else if (sub == 4 || sub == 5) {  /* commit, or the
                                              * actor's override */
                int force = sub == 5;
                int sx = force ? world_turn_force(*tx)
                               : world_turn_commit(*tx);
                int sy = force ? world_turn_force(*ty)
                               : world_turn_commit(*ty);
                CHECK(sx == sy,
                      "twin turn commits agree (refuse included)");
                if (sx == 1) { *tx = *ty = NULL; }   /* spent */
                /* a refused commit leaves CONFIRM alive: force or
                 * abort are the next honest moves, drawn later */
            } else if (sub == 7 || sub == 8) {  /* K2 (ADR-0124): the
                                              * staged write —
                                              * composition as a turn.
                                              * The preedit staged
                                              * TWICE (the second
                                              * REPLACES), the ledger
                                              * standing still */
                char f1[48], f2[48];
                world_obj_id id = (world_obj_id)pick(seed,
                        (unsigned long long)*max_id + 4);
                int s1x, s1y, s2x, s2y;
                snprintf(f1, sizeof(f1), "{\"x\":%llu}",
                         pick(seed, 100));
                snprintf(f2, sizeof(f2), "{\"x\":%llu}",
                         pick(seed, 100));
                s1x = world_turn_stage(*tx, id, "move", f1);
                s1y = world_turn_stage(*ty, id, "move", f1);
                s2x = world_turn_stage(*tx, id, "move", f2);
                s2y = world_turn_stage(*ty, id, "move", f2);
                CHECK(s1x == s1y && s2x == s2y,
                      "twin staged writes agree");
                if (s2x == 1) {
                    const char *gx = world_turn_get(*tx, id);
                    const char *gy = world_turn_get(*ty, id);
                    CHECK(gx && gy && strcmp(gx, gy) == 0 &&
                          strcmp(gx, f2) == 0,
                          "I14 the re-stage REPLACES (the provisional "
                          "state is the last stage's)");
                }
            } else if (sub == 6) {         /* a buffered erase (the
                                              * face the coverage ledger
                                              * found unwalked, ADR-
                                              * 0121): the object
                                              * leaves the provisional
                                              * world, the ledger does
                                              * not move */
                world_obj_id id = (world_obj_id)pick(seed,
                        (unsigned long long)*max_id + 4);
                int ex = world_turn_erase(*tx, id);
                int ey = world_turn_erase(*ty, id);
                CHECK(ex == ey, "twin buffered erases agree");
            } else {                         /* abort: byte-identity */
                const char *dx = world_dump(x);
                char *before = (char *)malloc(strlen(dx) + 1);
                if (before) {
                    strcpy(before, dx);
                    world_turn_abort(*tx);
                    world_turn_abort(*ty);
                    CHECK(strcmp(before, world_dump(x)) == 0,
                          "I10 abort leaves the ledger byte-identical");
                    free(before);
                }
                *tx = *ty = NULL;
            }
            if (*tx && *ty)
                CHECK(world_turn_status(*tx) == world_turn_status(*ty),
                      "twin turn statuses agree");
        }
        break;
    }
    case 20: {                           /* K3: settle — the derive
                                          * recomputes by tracked
                                          * dependency against the
                                          * PRESENTED world (buffered
                                          * acts included) */
        size_t nx = world_settle(x);
        size_t ny = world_settle(y);
        double vx = world_derive_value(x, "total");
        double vy = world_derive_value(y, "total");
        double cx = world_derive_value(x, "total-plus");
        double cy = world_derive_value(y, "total-plus");
        CHECK(nx == ny, "twin settles agree (count evaluated)");
        CHECK(vx == vy, "twin derive values agree");
        CHECK(cx == cy, "twin CHAIN values agree (I12)");
        CHECK(cx == vx + 1.0, "I12 the chain composes (plus-one)");
        CHECK(!world_derive_dirty(x, "total") &&
              !world_derive_dirty(y, "total"),
              "I11 clean right after settle");
        CHECK(!world_derive_dirty(x, "total-plus") &&
              !world_derive_dirty(y, "total-plus"),
              "I12 the chain is clean right after settle");
        break;
    }
    case 22: {                           /* L5 (ADR-0123): the
                                          * semantics snapshot under
                                          * the twin oracle — the
                                          * channel must be a pure
                                          * projection: identical
                                          * committed frames answer
                                          * identical bytes (I13),
                                          * and the change stream
                                          * must match the readout
                                          * (the same pair of frame
                                          * tables) */
        world_sem *sx = world_semantics(x);
        world_sem *sy = world_semantics(y);
        CHECK((sx == NULL) == (sy == NULL),
              "twin snapshots agree on emptiness (I13)");
        if (sx && sy) {
            const char *txs = world_sem_serialize(sx);
            const char *tys = world_sem_serialize(sy);
            CHECK(txs && tys && strcmp(txs, tys) == 0,
                  "I13 twin snapshots byte-identical");
            {
                world_sem_change cx[8], cy[8];
                size_t nx = world_sem_changes(x, cx, 8);
                size_t ny = world_sem_changes(y, cy, 8);
                const world_trace *tr = world_trace_last(x);
                CHECK(nx == ny, "I13 twin change streams agree");
                if (tr) {
                    /* the readout is a RECORD of the frame that made
                     * it; the stream recomputes against the pair of
                     * frame tables the VISIBLE prefix still claims.
                     * The pair live (floor < seq <= len — a folded
                     * entry answers as the epoch, at() is NOT the
                     * probe for a live frame) -> the counts MUST
                     * match; a pair gone -> the stream reads empty
                     * (the A8 residual, pinned by the battery) */
                    world_seq len = (world_seq)world_len(x);
                    world_seq floor = world_floor(x);
                    int live = tr->to > floor && tr->to <= len &&
                               (tr->from == 0 ||
                                (tr->from > floor && tr->from <= len));
                    if (live)
                        CHECK(nx == (size_t)(tr->added + tr->removed +
                                    tr->changed),
                              "I13 the stream IS the readout (counts)");
                    else
                        CHECK(nx == 0,
                              "I13 a gone pair reads EMPTY (residual)");
                }
            }
            world_sem_free(sx);
            world_sem_free(sy);
        }
        break;
    }
    case 21: {                           /* K4: affordances — a
                                          * function of current
                                          * fields, read from the
                                          * same fold (no second
                                          * store to drift) */
        const char *vx[8], *vy[8];
        world_obj_id id = (world_obj_id)pick(seed,
                (unsigned long long)*max_id + 4);
        size_t nx = world_affordances(x, id, vx, 8);
        size_t ny = world_affordances(y, id, vy, 8);
        size_t i;
        CHECK(nx == ny, "twin affordance counts agree");
        for (i = 0; i < nx && i < 8; i++)
            CHECK(strcmp(vx[i], vy[i]) == 0,
                  "twin affordance verbs agree");
        break;
    }
    case 23: {                           /* L5 (ADR-0126): the text
                                          * positions — the cluster
                                          * walks on PRNG bytes (the
                                          * invalid-UTF-8 degrade
                                          * included) and on the
                                          * twins' own presented text
                                          * (I15) */
        unsigned char buf[24];
        size_t blen = 1 + (size_t)pick(seed, sizeof(buf));
        size_t i2, p = 0, steps = 0;
        int okf = 1, okb = 1;
        for (i2 = 0; i2 < blen; i2++)
            buf[i2] = (unsigned char)pick(seed, 256);
        while (p < blen && steps <= blen + 1) {
            size_t q = world_text_cluster_next((const char *)buf,
                                               blen, p);
            if (q <= p ||
                (q < blen &&
                 !world_text_is_boundary((const char *)buf, blen, q))) {
                okf = 0;
                break;
            }
            p = q;
            steps++;
        }
        if (steps > blen + 1 || p != blen) okf = 0;
        p = blen;
        steps = 0;
        while (p > 0 && steps <= blen + 1) {
            size_t q = world_text_cluster_prev((const char *)buf,
                                               blen, p);
            if (q >= p ||
                (q > 0 &&
                 !world_text_is_boundary((const char *)buf, blen, q))) {
                okb = 0;
                break;
            }
            p = q;
            steps++;
        }
        if (steps > blen + 1 || p != 0) okb = 0;
        CHECK(okf, "I15 the forward cluster walk never stalls, "
                   "lands only on boundaries");
        CHECK(okb, "I15 the backward cluster walk never stalls, "
                   "lands only on boundaries");
        {
            world_sem *sx = world_semantics(x);
            world_sem *sy = world_semantics(y);
            CHECK((sx == NULL) == (sy == NULL),
                  "I15 twin snapshots agree on emptiness");
            if (sx && sy) {
                size_t cx = world_sem_count(sx);
                size_t cy = world_sem_count(sy);
                const world_sem_node *row = NULL;
                size_t r;
                CHECK(cx == cy, "I15 twin snapshot counts agree");
                for (r = 0; r < cx && !row; r++) {
                    const world_sem_node *a = world_sem_at(sx, r);
                    if (a && a->text) row = a;
                }
                if (row) {
                    /* the twins' presented text is the same bytes
                     * (I13); the pure walk must answer the same
                     * chain on both — the second twin's row is
                     * found by CONTENT, not index (the snapshot
                     * walk is the same on both) */
                    const char *tx = row->text;
                    size_t len = strlen(tx), q = 0, seen = 0;
                    const world_sem_node *b = NULL;
                    int ok = 1;
                    for (r = 0; r < cy && !b; r++) {
                        const world_sem_node *c = world_sem_at(sy, r);
                        if (c && c->text && strcmp(c->text, tx) == 0)
                            b = c;
                    }
                    ok = (b != NULL);   /* the twin holds the same
                                         * bytes (I13); the walk is
                                         * the pure-function half */
                    while (ok && q < len && seen <= len + 1) {
                        size_t nx2 = world_text_cluster_next(tx,
                                                             len, q);
                        if (nx2 <= q) ok = 0;
                        else { q = nx2; seen++; }
                    }
                    CHECK(ok && q == len,
                          "I15 the twins' presented text walks to "
                          "one chain");
                }
                world_sem_free(sx);
                world_sem_free(sy);
            }
        }
        break;
    }
    default: break;
    }
}

/* ================= harness_one: one seeded campaign ============== */

static void harness_one(unsigned long long seed)
{
    world *x = world_open("fuzz");
    world *y = world_open("fuzz");       /* the twin: same name, so
                                        * root paths match and the
                                        * dumps can be identical */
    world_interactor *mx = world_interactor_new(x, "press", "idle",
                                              PRESS_TABLE, 2);
    world_interactor *my = world_interactor_new(y, "press", "idle",
                                              PRESS_TABLE, 2);
    unsigned long long s = seed;
    char *acc = NULL;                 /* the stitch material (I8):
                                        * x's archive segments, in
                                        * the order handed out */
    size_t acc_len = 0;
    world_protocol *px[POOL], *py[POOL];  /* the handle pool (I9):
                                        * NULL = empty slot; the
                                        * handles themselves are
                                        * session-registered and
                                        * freed by world_close */
    world_turn *tx = NULL, *ty = NULL; /* the open turn (I10): the
                                        * session's own single-turn
                                        * state, OPEN ACROSS OPS so
                                        * machine acts can cross its
                                        * base; freed by world_close */
    world_obj_id max_id = 0;           /* the mint ceiling the ids
                                        * are drawn under (twin-
                                        * agreed by construction) */
    int step;

    for (step = 0; step < POOL; step++) { px[step] = NULL; py[step] = NULL; }
    world_vocab_define(x, &rect_def);   /* K4's vocabulary, both twins */
    world_vocab_define(y, &rect_def);
    (void)world_derive_new(x, "total", d_total, NULL);   /* K3 */
    (void)world_derive_new(y, "total", d_total, NULL);
    (void)world_derive_new(x, "total-plus", d_total_plus, NULL);  /* the
                                        * chain (ADR-0120): a derive
                                        * reading a derive */
    (void)world_derive_new(y, "total-plus", d_total_plus, NULL);
    world_mount(x, mx, "/fuzz/b1");
    world_mount(y, my, "/fuzz/b1");

    for (step = 0; step < 64 && g_fail == 0; step++) {
        apply_op(x, y, mx, my, &s, &acc, &acc_len, px, py, &tx, &ty,
                 &max_id);
        check_invariants(x, y);
        CHECK(world_frame_audit(x) == world_frame_audit(y),
              "I10 twin audits agree (ghosts and provenance)");
        if (tx && ty)
            CHECK(world_turn_status(tx) == world_turn_status(ty),
                  "I10 twin turn statuses agree");
    }
    check_raster(x, y);
    free(acc);
    world_close(x);
    world_close(y);
}

/* ================= the two drivers =============================== */

#ifndef FUZZ_NO_LIBFUZZER
int LLVMFuzzerTestOneInput(const unsigned char *data, size_t size)
{
    unsigned long long seed = 0xC0FFEEULL;
    size_t i;
    for (i = 0; i < size; i++)
        seed = seed * 31ULL + data[i];
    if (!size) seed += 1ULL;
    harness_one(seed);
    return 0;
}
#endif /* FUZZ_NO_LIBFUZZER */

#ifdef FUZZ_STANDALONE
int main(int argc, char **argv)
{
    unsigned long long seed =
        argc > 1 ? strtoull(argv[1], NULL, 0) : 0xC0FFEEULL;
    unsigned long long iters =
        argc > 2 ? strtoull(argv[2], NULL, 0) : 20000ULL;
    unsigned long long i;
    for (i = 0; i < iters; i++) {
        harness_one(seed + i);
        if (g_fail) {
            fprintf(stderr,
                    "fuzz_world: FAILED at iteration %llu "
                    "(seed %llu)\n", i, seed + i);
            return 1;
        }
    }
    printf("fuzz_world: %llu iterations, all invariants held "
           "(seed %llu)\n", iters, seed);
    return 0;
}
#endif /* FUZZ_STANDALONE */
