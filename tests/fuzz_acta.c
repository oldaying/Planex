/*
 * fuzz_acta.c — the Acta kernel's fuzz harness (ADR-0101): the
 * dual-driver campaign ADR-0090 templated, repointed at the only
 * kernel the tree has. ADR-0090's own deferral note named this
 * leg ("fuzz the tape kernel next — the kernel's input surface is
 * the API (append/fold/compact sequences)"); with the legacy tree
 * retired, the Acta kernel IS that surface, and the campaign's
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
 * applied to TWO actas opened with the same name — the twin is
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
 *
 * Not in tests/MANIFEST by design (ADR-0090's rule): the manifest
 * is the per-push assertion battery; the campaign is a nightly
 * trend gate. Build: make fuzz_acta [ITERS=n] [SEED=n].
 */
#include "planex/acta.h"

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
};
#define NKINDS ((int)(sizeof(KINDS) / sizeof(KINDS[0])))

static const char *const TEXTS[] = {
    "count = 0", "+1", "-1", "OK", "OVERLONG", "the acta raster",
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

static const acta_transition PRESS_TABLE[] = {
    { "press",   "idle",    "press.begin",  "pressed" },
    { "release", "pressed", "press.commit", "idle"    },
};

/* ================= the invariant checker ======================== */

static int g_fail = 0;

#define CHECK(cond, msg) do {                                        \
    if (!(cond)) {                                                   \
        fprintf(stderr, "FUZZ FAIL: %s\n", msg);                     \
        g_fail++;                                                    \
    }                                                                \
} while (0)

typedef struct { int n; } count_acc;

static void count_records(void *acc, const acta_entry *e)
{
    (void)e;
    ((count_acc *)acc)->n++;
}

static void check_invariants(acta *x, acta *y)
{
    acta_seq floor = acta_floor(x), cur = (acta_seq)acta_len(x);
    acta_seq head = acta_head(x);
    acta_seq s;
    count_acc ca = { 0 };

    /* I2 cursor discipline. acta_head() is cursor-bounded BY
     * DESIGN (the header's contract: the invisible physical tail
     * is reachable only by redo, never by query) — so the head
     * clause is can_redo's, and the physical head is not asserted
     * (it has no public face; the redo twin-agreement covers it). */
    CHECK(floor <= cur, "I2 floor <= cursor");
    CHECK(head == cur, "I2 head is cursor-bounded by contract");
    CHECK((size_t)cur == acta_len(x), "I2 len == cursor");
    CHECK(acta_can_undo(x) == (cur > floor), "I2 can_undo");
    CHECK(acta_can_redo(x) == acta_can_redo(y), "I2 twin can_redo");
    CHECK(floor == acta_floor(y), "I2 twin floor agrees");

    /* I3 at-bounds */
    CHECK(acta_at(x, 0) == NULL, "I3 at(0) NULL");
    CHECK(acta_at(x, head + 1) == NULL, "I3 at(head+1) NULL");
    CHECK(acta_at(x, cur + 1) == NULL, "I3 at(cursor+1) NULL");
    for (s = 1; s <= cur; s++) {
        const acta_entry *e = acta_at(x, s);
        CHECK(e != NULL, "I3 at(s) non-NULL in [1..cursor]");
        if (e && floor > 0 && s <= floor)
            CHECK(strcmp(e->kind, "acta.compact") == 0,
                  "I3 folded seq answers as the epoch");
    }

    /* I4 fold-count */
    acta_fold(x, count_records, &ca);
    CHECK(ca.n == (int)((floor > 0 ? 1 : 0) + (size_t)(cur - floor)),
          "I4 fold visits epoch-once + live window");

    /* I5 determinism: dump twice + the twin session */
    {
        const char *d1 = acta_dump(x);
        const char *d2 = acta_dump(x);
        const char *dy = acta_dump(y);
        CHECK(strcmp(d1, d2) == 0, "I5 dump stable across calls");
        CHECK(strcmp(d1, dy) == 0, "I5 twin dumps byte-identical");
    }

    /* I6 why-chains strictly decrease and stay visible */
    for (s = 1; s <= cur && s <= 64; s += (cur > 64 ? 7 : 1)) {
        acta_seq chain[8];
        size_t d = acta_why(x, s, chain, 8), i;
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
static void check_raster(acta *x, acta *y)
{
    acta_raster *r1 = acta_raster_new(48, 32);
    acta_raster *r2 = acta_raster_new(48, 32);
    acta_raster *r3 = acta_raster_new(48, 32);
    int i, same = 1, rsame = 1;
    if (!r1 || !r2 || !r3) {
        acta_raster_free(r1);
        acta_raster_free(r2);
        acta_raster_free(r3);
        return;
    }
    acta_raster_render(x, r1);
    acta_raster_render(y, r2);
    for (i = 0; i < 48 * 32; i++) {
        int px = i % 48, py = i / 48;
        if (acta_raster_pixel(r1, px, py) !=
            acta_raster_pixel(r2, px, py)) { same = 0; break; }
    }
    CHECK(same, "I7 twin rasters identical");
    /* the region law: a fixed interior region of x */
    acta_raster_render_region(x, r3, 8, 6, 24, 16);
    for (i = 0; i < 48 * 32; i++) {
        int px = i % 48, py = i / 48;
        int inside = px >= 8 && px < 32 && py >= 6 && py < 22;
        if (inside) {
            if (acta_raster_pixel(r1, px, py) !=
                acta_raster_pixel(r3, px, py)) { rsame = 0; break; }
        } else if (acta_raster_pixel(r3, px, py) != 0x00FFFFFFu) {
            rsame = 0;
            break;
        }
    }
    CHECK(rsame, "I7 the region law holds under random frames");
    acta_raster_free(r1);
    acta_raster_free(r2);
    acta_raster_free(r3);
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

static void apply_op(acta *x, acta *y, acta_interactor *mx,
                     acta_interactor *my, unsigned long long *seed,
                     char **acc, size_t *acc_len,
                     acta_protocol *px[POOL], acta_protocol *py[POOL])
{
    unsigned long long op = pick(seed, 16);
    switch (op) {
    case 0: case 1: case 2: {          /* commit; sometimes with a
                                        * random (possibly invalid)
                                        * justification */
        char payload[48];
        const char *kind = KINDS[pick(seed, NKINDS)];
        acta_seq just = 0;
        int njust = 0;
        int actor = (int)pick(seed, 2);
        snprintf(payload, sizeof(payload), "{\"n\":%llu}",
                 pick(seed, 100));
        if (pick(seed, 2)) {
            just = (acta_seq)(1 + pick(seed,
                    (unsigned long long)acta_len(x) + 4));
            njust = 1;                  /* may cite the invisible:
                                          * both twins must reject */
        }
        {
            acta_seq sx = acta_commit(x, kind, payload,
                                      njust ? &just : NULL, njust,
                                      (acta_actor)actor, NULL);
            acta_seq sy = acta_commit(y, kind, payload,
                                      njust ? &just : NULL, njust,
                                      (acta_actor)actor, NULL);
            CHECK(sx == sy, "twin commits agree (accept or reject)");
        }
        break;
    }
    case 3: {
        acta_seq ux = acta_undo(x), uy = acta_undo(y);
        CHECK(ux == uy, "twin undos agree");
        break;
    }
    case 4: {
        acta_seq rx = acta_redo(x), ry = acta_redo(y);
        CHECK(rx == ry, "twin redos agree");
        break;
    }
    case 5: case 6: {                   /* a random frame on both */
        acta_node *rx = acta_frame_begin(x);
        acta_node *ry = acta_frame_begin(y);
        int kids = (int)pick(seed, 4), k;
        for (k = 0; k < kids; k++) {
            const char *nm = TEXTS[pick(seed, NTEXTS)];
            const char *tx = TEXTS[pick(seed, NTEXTS)];
            acta_node *cx = acta_node_child(rx, "label", nm);
            acta_node *cy = acta_node_child(ry, "label", nm);
            acta_node_text(cx, tx);
            acta_node_text(cy, tx);
            if (pick(seed, 2)) {
                double x0 = (double)pick(seed, 60);
                double y0 = (double)pick(seed, 40);
                double w = 1.0 + (double)pick(seed, 30);
                double h = 1.0 + (double)pick(seed, 24);
                acta_node_rect(cx, x0, y0, w, h);
                acta_node_rect(cy, x0, y0, w, h);
            }
            if (pick(seed, 2)) {
                const char *c = COLORS[pick(seed, NCOLORS)];
                acta_node_flag(cx, "bg", c);
                acta_node_flag(cy, "bg", c);
            }
        }
        {
            acta_seq fx = acta_frame_end(x);
            acta_seq fy = acta_frame_end(y);
            CHECK(fx == fy, "twin frames agree");
        }
        break;
    }
    case 7: {                            /* compaction, random window
                                          * and checkpoint; the handed-
                                          * out segment accumulates
                                          * into the stitch material */
        size_t keep = (size_t)pick(seed,
                (unsigned long long)acta_len(x) + 2);
        const char *cp = pick(seed, 2) ? "{\"count\":9}" : NULL;
        char *ax = NULL, *ay = NULL;
        acta_seq fx = acta_compact(x, keep, cp, &ax);
        acta_seq fy = acta_compact(y, keep, cp, &ay);
        CHECK(fx == fy, "twin compactions agree");
        if (fx > 0) {
            CHECK(acta_floor(x) == fx, "compact returns the floor");
            CHECK(acta_at(x, fx) != NULL &&
                  strcmp(acta_at(x, fx)->kind, "acta.compact") == 0,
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
        acta_seq sx = acta_dispatch(x, mx, ev, "/fuzz/b1");
        acta_seq sy = acta_dispatch(y, my, ev, "/fuzz/b1");
        CHECK(sx == sy, "twin dispatches agree");
        break;
    }
    case 9: {                            /* a typed command */
        double px = (double)pick(seed, 48);
        double py = (double)pick(seed, 32);
        acta_seq sx = acta_command(x, "/fuzz/b1", "activate", px, py);
        acta_seq sy = acta_command(y, "/fuzz/b1", "activate", px, py);
        CHECK(sx == sy, "twin commands agree");
        break;
    }
    case 10: {                           /* a behavior's commit */
        acta_seq sx = acta_commit(x, "behavior.commit",
                                  "{\"name\":\"w\"}", NULL, 0,
                                  ACTA_MACHINE, NULL);
        acta_seq sy = acta_commit(y, "behavior.commit",
                                  "{\"name\":\"w\"}", NULL, 0,
                                  ACTA_MACHINE, NULL);
        CHECK(sx == sy, "twin behavior commits agree");
        break;
    }
    case 11:                             /* a protocol step (the
                                          * kernel treats kinds as
                                          * opaque text; the guard
                                          * paths get exercised by
                                          * compaction attempts) */
        (void)acta_commit(x, "protocol.open",
                          "{\"name\":\"p\"}", NULL, 0,
                          ACTA_MACHINE, NULL);
        (void)acta_commit(y, "protocol.open",
                          "{\"name\":\"p\"}", NULL, 0,
                          ACTA_MACHINE, NULL);
        break;
    case 12: {                           /* the round-trip oracle
                                          * (ADR-0103): whatever the
                                          * interleavings produced,
                                          * the stitched archive
                                          * must rebuild it exactly */
        const char *dx = acta_dump(x);
        acta_seq floor = acta_floor(x);
        char *text;
        acta *scratch;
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
        scratch = acta_open("fuzz");
        n = acta_restore(scratch, text);
        CHECK(n == (long)acta_len(x),
              "I8 restores exactly the visible prefix");
        CHECK(n > 0 ? strcmp(acta_dump(scratch), text) == 0 : 1,
              "I8 dump . restore = identity");
        acta_close(scratch);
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
        acta_seq s = (acta_seq)(1 + pick(seed,
                (unsigned long long)acta_len(x) + 3));
        acta_protocol *ax = acta_protocol_adopt(x, s);
        acta_protocol *ay = acta_protocol_adopt(y, s);
        CHECK((ax == NULL) == (ay == NULL),
              "twin adoptions agree (accept or reject)");
        /* one live probe through the lens, then the same answers:
        * is_open is a fold, the twins hold the same fold */
        CHECK(acta_protocol_is_open(ax) == acta_protocol_is_open(ay),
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
        acta_protocol *ax = NULL, *ay = NULL;
        if (px[slot] != NULL) break;      /* the pool slot is taken:
                                           * an op spent, a state
                                           * kept — the campaign does
                                           * not force progress */
        ax = acta_protocol_open(x, nm, "fuzz");
        ay = acta_protocol_open(y, nm, "fuzz");
        CHECK((ax == NULL) == (ay == NULL),
              "twin handle opens agree");
        if (ax && ay) {
            px[slot] = ax;
            py[slot] = ay;
            CHECK(acta_protocol_is_open(ax),
                  "the fresh lens answers open");
            CHECK(acta_protocol_is_open(ax) ==
                  acta_protocol_is_open(ay),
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
        acta_protocol *ax = px[slot], *ay = py[slot];
        if (!ax || !ay) break;            /* empty slot: a no-op draw */
        if (complete) {
            acta_seq sx = acta_protocol_complete(ax, pay);
            acta_seq sy = acta_protocol_complete(ay, pay);
            CHECK(sx == sy,
                  "twin completes agree (accept or refuse)");
        } else {
            acta_seq sx = acta_protocol_cancel(ax, pay);
            acta_seq sy = acta_protocol_cancel(ay, pay);
            CHECK(sx == sy,
                  "twin cancels agree (accept or refuse)");
        }
        CHECK(acta_protocol_is_open(ax) == acta_protocol_is_open(ay),
              "twin lenses agree on is_open after the touch");
        break;
    }
    default: break;
    }
}

/* ================= harness_one: one seeded campaign ============== */

static void harness_one(unsigned long long seed)
{
    acta *x = acta_open("fuzz");
    acta *y = acta_open("fuzz");       /* the twin: same name, so
                                        * root paths match and the
                                        * dumps can be identical */
    acta_interactor *mx = acta_interactor_new(x, "press", "idle",
                                              PRESS_TABLE, 2);
    acta_interactor *my = acta_interactor_new(y, "press", "idle",
                                              PRESS_TABLE, 2);
    unsigned long long s = seed;
    char *acc = NULL;                 /* the stitch material (I8):
                                        * x's archive segments, in
                                        * the order handed out */
    size_t acc_len = 0;
    acta_protocol *px[POOL], *py[POOL];  /* the handle pool (I9):
                                        * NULL = empty slot; the
                                        * handles themselves are
                                        * session-registered and
                                        * freed by acta_close */
    int step;

    for (step = 0; step < POOL; step++) { px[step] = NULL; py[step] = NULL; }
    acta_mount(x, mx, "/fuzz/b1");
    acta_mount(y, my, "/fuzz/b1");

    for (step = 0; step < 64 && g_fail == 0; step++) {
        apply_op(x, y, mx, my, &s, &acc, &acc_len, px, py);
        check_invariants(x, y);
    }
    check_raster(x, y);
    free(acc);
    acta_close(x);
    acta_close(y);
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
                    "fuzz_acta: FAILED at iteration %llu "
                    "(seed %llu)\n", i, seed + i);
            return 1;
        }
    }
    printf("fuzz_acta: %llu iterations, all invariants held "
           "(seed %llu)\n", iters, seed);
    return 0;
}
#endif /* FUZZ_STANDALONE */
