/*
 * restore.c — the world kernel's law L2, the persistence half: the
 * restore leg (ADR-0103).
 *
 * ADR-0100 handed the folded prefix to the caller as ARCHIVE TEXT —
 * canonical dump lines, stitchable in order — and registered the gap
 * this file closes: "a session-restore format (archive → new
 * session) is not in the kernel." Restore is that format's read
 * half, and it obeys the one discipline that makes it world's
 * instead of a feature: THE SINGLE GATE. A restored entry is a real
 * entry — appended by world__commit like any other act, auditable,
 * undoable, re-dumpable. There is no bulk-load back door, no
 * identity forging (the parser REFUSES a seq the session will not
 * assign, and a tick that disagrees with it), and no second clock
 * (a forged tick is the exact corruption L1 exists to prevent).
 *
 * The format is the dump's, byte for byte:
 *
 *   seq|tick|actor|kind|just=[j1,j2,...]|payload-to-end-of-line
 *
 * The inverse table: every field the dump writes, the parser reads;
 * every field the dump omits (wall_ms — display-only, never causal)
 * the parser does not accept. The typed header (world_meta) is not a
 * dump column — it is REBUILT from the payload by the writers'
 * inverse table (dispatch's {"machine","on","from","to"}, the
 * command's {"on"}, the protocol writers' {"name"} → machine), so a
 * restored machine fold lands where the original's did. The
 * canonicalization is stated, not hidden: an app payload that
 * carries these keys opts into the meta rule by construction.
 *
 * Atomicity: the whole text is parsed and validated BEFORE the
 * first replay — an archive restores whole or not at all. The only
 * mid-replay failure left is allocation, and its rollback is
 * internal (the kernel never leaves a half-restored ledger visible).
 *
 * Plane tag: WORLD-CORE (the ledger's persistence; no derived law is
 * consulted — behaviors, mounts and handles are caller-owned
 * objects a replay rebuilds HISTORY for, not live pointers).
 */
#include "world_internal.h"

#include <limits.h>
#include <stdio.h>

/* ================= the parsed line ================================= */

typedef struct {
    world_seq  seq;
    world_seq  tick;
    int       human;      /* 1 = WORLD_HUMAN, 0 = WORLD_MACHINE */
    char     *kind;       /* owned */
    world_seq *just;       /* owned array; NULL iff njust == 0 */
    int       njust;
    char     *payload;    /* owned; "" when the line ended bare */
} rline;

static void rline_scrub(rline *r)
{
    free(r->kind);
    free(r->just);
    free(r->payload);
    r->kind = NULL;
    r->just = NULL;
    r->payload = NULL;
}

/* Parse a decimal field, digits only. min1: require >= 1 (seqs and
 * justs are 1-based; a 0 is malformed, not zero-padded). Refuses
 * overflow (a forged 30-digit instant is not an instant). */
static int parse_num(const char **pp, world_seq *out, int min1)
{
    const char *p = *pp;
    world_seq v = 0;
    int any = 0;
    while (*p >= '0' && *p <= '9') {
        int d = *p - '0';
        if (v > (LLONG_MAX - d) / 10) return 0;
        v = v * 10 + d;
        any = 1;
        p++;
    }
    if (!any) return 0;
    if (min1 && v < 1) return 0;
    *pp = p;
    *out = v;
    return 1;
}

/* Slice [beg, end) into an owned NUL-terminated copy. NULL on OOM
 * or when asked for a copy of nothing (the caller distinguishes). */
static char *slice_dup(const char *beg, const char *end)
{
    size_t len = (size_t)(end - beg);
    char *s = (char *)malloc(len + 1);
    if (!s) return NULL;
    memcpy(s, beg, len);
    s[len] = '\0';
    return s;
}

/* Parse ONE line of the archive at *pp (bounded by its '\n', or the
 * text's end for a final bare line). On success *pp advances past
 * the newline and *out owns its strings. Returns 0 on any syntax
 * error (nothing owned left behind — the caller scrubs *out). */
static int parse_line(const char **pp, rline *out)
{
    const char *p = *pp;
    const char *nl = strchr(p, '\n');
    const char *end = nl ? nl : (p + strlen(p));
    const char *q;
    world_seq v;
    int i, njust = 0;
    world_seq *justv = NULL;

    memset(out, 0, sizeof(*out));

    /* an empty line is not an entry ("\n" alone, or a blank tail) */
    if (p == end) return 0;

    /* 1. seq — the identity the session must be about to assign */
    if (!parse_num(&p, &v, 1)) return 0;
    out->seq = v;
    if (*p != '|') return 0;
    p++;

    /* 2. tick — must equal seq (checked by the caller; parsed here
     * so a non-numeric field is a syntax refusal, not a mismatch) */
    if (!parse_num(&p, &v, 1)) return 0;
    out->tick = v;
    if (*p != '|') return 0;
    p++;

    /* 3. actor */
    if (strncmp(p, "human|", 6) == 0) {
        out->human = 1;
        p += 6;
    } else if (strncmp(p, "machine|", 8) == 0) {
        out->human = 0;
        p += 8;
    } else {
        return 0;
    }

    /* 4. kind — non-empty, up to the field separator. A '\n' before
     * the '|' is malformed (the kind column must stay on the line);
     * a '|' inside a kind cannot round-trip and is refused at the
     * gate itself (ADR-0103's reserved-character guard). */
    q = p;
    while (q < end && *q != '|') q++;
    if (q == p || q >= end) return 0;
    out->kind = slice_dup(p, q);
    if (!out->kind) return 0;
    p = q + 1;

    /* 5. the justification list: "just=[]" or "just=[d,d,...]".
     * Strict grammar: digits, then (comma digits)* — a leading,
     * trailing, or doubled comma is malformed, not tolerated. */
    if (strncmp(p, "just=[", 6) != 0) return 0;
    p += 6;
    q = p;
    while (q < end && *q != ']') {
        if (*q >= '0' && *q <= '9') { q++; continue; }
        if (*q == ',' && q > p && q[-1] >= '0' && q[-1] <= '9') {
            q++;
            continue;
        }
        return 0;
    }
    if (q >= end) return 0;  /* no ']' inside the line */
    /* count the ITEMS (not the digits — the campaign's first run
     * caught the draft counting non-comma CHARACTERS, so a two-
     * digit just read as two items and its second slot was
     * uninitialized garbage): items = commas + 1, non-empty only */
    if (p < q) {
        const char *r = p;
        njust = 1;
        while (r < q) {
            if (*r == ',') njust++;
            r++;
        }
    }
    if (njust > 0) {
        const char *r;
        /* calloc, not malloc: the array is provably zeroed, so a
         * hypothetical under-fill reads 0 — which the caller's
         * `just < 1` validation refuses (safe by construction,
         * and provable for the static analyzer) */
        justv = (world_seq *)calloc((size_t)njust, sizeof(world_seq));
        if (!justv) { rline_scrub(out); return 0; }
        i = 0;
        r = p;
        for (;;) {
            if (i >= njust) {         /* the count and the fill
                                     * must agree; this guard
                                     * makes the bound explicit
                                     * where the analyzer cannot
                                     * prove it from the grammar */
                free(justv);
                rline_scrub(out);
                return 0;
            }
            if (!parse_num(&r, &v, 1)) {
                free(justv);
                rline_scrub(out);
                return 0;
            }
            justv[i++] = v;
            if (r == q) break;
            if (*r != ',' || r + 1 == q) {   /* not a comma, or a
                                             * trailing one */
                free(justv);
                rline_scrub(out);
                return 0;
            }
            r++;
        }
    }
    out->just = justv;
    out->njust = njust;
    p = q + 1;               /* past ']' */
    if (*p != '|') { rline_scrub(out); return 0; }
    p++;

    /* 6. payload — the rest of the line, '|' allowed inside (the
     * parser is positional: the payload is the remainder, not a
     * delimited column). A '\n' inside a payload cannot round-trip
     * and is refused at the gate (the same guard). */
    out->payload = slice_dup(p, end);
    if (!out->payload) { rline_scrub(out); return 0; }

    *pp = nl ? nl + 1 : end;
    return 1;
}

/* ============= the meta reconstruction (the writers' inverse) ======
 *
 * The dump carries the payload verbatim, and the kernel's own
 * committers are self-describing: dispatch writes the full header
 * into its payload, the command writes its object, the protocol
 * writers write the promise's name where meta.machine carried it.
 * Restore rebuilds the typed header from those fields — first
 * occurrence of each key, value to the closing quote (the exact
 * inverse of the snprintf that wrote it; the writers do not escape,
 * so neither does the scanner). */
/* find_value: the mutable-face wrapper the replay uses — the span
 * comes back as a writable pointer into the caller's scan copy so
 * the meta values can be terminated in place (the payload itself is
 * never touched). */
static char *find_value(char *payload, const char *key, char **endp)
{
    size_t len;
    const char *v = world__payload_value(payload, key, &len);
    if (!v) return NULL;
    *endp = (char *)(v + len);   /* payload is mutable here by
                                  * contract; the cast carries the
                                  * span's provenance, nothing more */
    return (char *)v;
}

/* The payload's string value for `key` (first occurrence, the span
 * between the quotes), WITHOUT mutating anything — the const-face
 * twin of the replay scanner above, shared with protocol.c's
 * adopt (ADR-0105). Returns the span's start (borrowed) and
 * writes its length to *len_out when non-NULL; NULL when the key
 * is absent or its value unterminated. Same grammar as the
 * writers' inverse table: flat first occurrence, no escaping in
 * the kernel writers' own fields. */
const char *world__payload_value(const char *payload, const char *key,
                                size_t *len_out)
{
    char pat[24];
    const char *hit, *end;
    size_t pl;
    int sn;
    if (!payload || !key) return NULL;
    pl = strlen(key);
    if (pl + 5 > sizeof(pat)) return NULL;    /* "key":" + NUL */
    sn = snprintf(pat, sizeof(pat), "\"%s\":\"", key);
    if (sn <= 0 || (size_t)sn >= sizeof(pat)) return NULL;
    hit = strstr(payload, pat);
    if (!hit) return NULL;
    hit += sn;
    end = strchr(hit, '"');
    if (!end) return NULL;          /* unterminated: not our writer */
    if (len_out) *len_out = (size_t)(end - hit);
    return hit;                     /* the value runs [hit, end) */
}

/* Replay one parsed line through the single gate. Returns the seq
 * the gate assigned (== r->seq on success) or 0 on failure (the
 * allocation path only — everything semantic was pre-validated). */
static world_seq replay_one(world *a, rline *r)
{
    char *scan;             /* a WORKING copy: the meta values are
                             * terminated here, never in the payload
                             * itself — the gate strdups the payload
                             * verbatim, and a terminated payload
                             * would be stored truncated (the bug
                             * the persistence law's first draft
                             * caught: the restored command line
                             * ended at its first meta value) */
    char *vals[5] = { NULL, NULL, NULL, NULL, NULL };
    char *ends[5] = { NULL, NULL, NULL, NULL, NULL };
    const char *machine = NULL, *on = NULL, *from = NULL, *to = NULL;
    const char *protocol_name = NULL;
    world_seq got;
    int nv = 0, i;

    scan = world_strdup(r->payload);   /* never NULL: "" at minimum */
    if (!scan) return 0;

    /* the dispatch shape: all four header fields in the payload
     * (assignments kept OUT of the conditions — the analyzer's
     * bugprone-assignment-in-if rule, and honestly clearer) */
    vals[nv] = find_value(scan, "machine", &ends[nv]);
    if (vals[nv]) { machine = vals[nv]; nv++; }
    vals[nv] = find_value(scan, "on", &ends[nv]);
    if (vals[nv]) { on = vals[nv]; nv++; }
    vals[nv] = find_value(scan, "from", &ends[nv]);
    if (vals[nv]) { from = vals[nv]; nv++; }
    vals[nv] = find_value(scan, "to", &ends[nv]);
    if (vals[nv]) { to = vals[nv]; nv++; }
    /* the protocol rule: the promise's name rode meta.machine on
     * exactly the three protocol kinds (protocol.c's writers) */
    if (!machine &&
        (strcmp(r->kind, "protocol.open") == 0 ||
         strcmp(r->kind, "protocol.complete") == 0 ||
         strcmp(r->kind, "protocol.cancel") == 0)) {
        vals[nv] = find_value(scan, "name", &ends[nv]);
        if (vals[nv]) { protocol_name = vals[nv]; nv++; }
    }

    /* temporary termination lives in the scan copy only; the gate
     * strdups both the meta pointers AND the pristine payload */
    for (i = 0; i < nv; i++) *ends[i] = '\0';
    got = world__commit(a, r->kind, r->payload, r->just, r->njust,
                       r->human ? WORLD_HUMAN : WORLD_MACHINE,
                       machine ? machine : protocol_name,
                       on, from, to);
    free(scan);
    return got;
}

/* ================= the public face ================================ */

long world_restore(world *a, const char *archive_text)
{
    rline *rs = NULL;
    size_t nrs = 0, caprs = 0, j;
    const char *p;
    world_seq expect;
    long restored = 0;
    size_t start_n, start_cursor, i;

    if (!a || !archive_text) return -1;
    /* restore touches only the confirmed present (the same
     * precondition as compaction): an undone tail is a live
     * decision a bulk replay must not truncate silently — the
     * caller confirms first, then restores, or does not. */
    if (a->cursor != a->n) return -1;
    if (!*archive_text) return 0;

    /* pass 1 — parse and validate the WHOLE text. Nothing is
     * mutated until every line agrees with the session it is about
     * to continue: an archive restores whole or not at all. */
    p = archive_text;
    expect = (world_seq)a->n + 1;
    while (*p) {
        rline r;
        if (!parse_line(&p, &r)) { rline_scrub(&r); goto refuse; }
        /* identity honesty: the session assigns dense seqs through
         * the gate; an archive that disagrees (a gap, a restart, a
         * foreign history spliced in) is not this session's past */
        if (r.seq != expect) { rline_scrub(&r); goto refuse; }
        /* L1: the identity IS the instant. A tick that disagrees
         * is a second clock — the corruption the law exists to
         * prevent, refused here exactly as the gate refuses a
         * justification from the future */
        if (r.tick != r.seq) { rline_scrub(&r); goto refuse; }
        /* the epoch is a live fold marker, not an act: a compacted
         * dump is not a stitched archive. The caller hands the
         * segments (plus the dump's live tail) — the recipe is in
         * the header and ADR-0103's Decision 6 */
        if (strcmp(r.kind, "world.epoch") == 0) {
            rline_scrub(&r);
            goto refuse;
        }
        /* justifications are backward-only: at replay time the
         * head is seq-1, so a pointer at seq-1 or beyond cites the
         * future (the gate would refuse it too; refusing here
         * keeps the whole op atomic) */
        for (j = 0; j < (size_t)r.njust; j++)
            if (r.just[j] < 1 || r.just[j] >= r.seq) {
                rline_scrub(&r);
                goto refuse;
            }
        if (nrs == caprs) {
            size_t ncap = caprs ? caprs * 2 : 32;
            rline *nr = (rline *)realloc(rs, ncap * sizeof(*nr));
            if (!nr) { rline_scrub(&r); goto refuse; }
            rs = nr;
            caprs = ncap;
        }
        rs[nrs++] = r;
        expect++;
    }

    /* pass 2 — replay through the single gate. The seq the gate
     * assigns MUST be the seq the archive claimed (they were
     * checked contiguous); a disagreement now is allocation
     * failure, and the rollback below leaves the ledger exactly as
     * it was (the partial slot is zeroed, not freed — a slot the
     * gate never memset may hold stale pointers from an old
     * truncation, and zeroing leaks at most the two strings of the
     * failed record under OOM: the honest price of never
     * double-freeing, registered in ADR-0103). */
    start_n = a->n;
    start_cursor = a->cursor;
    for (i = 0; i < nrs; i++) {
        if (replay_one(a, &rs[i]) != rs[i].seq) {
            size_t k;
            for (k = start_n - a->base; k < a->n - a->base; k++)
                world_free_rec(&a->entries[k]);
            if (a->n - a->base < a->cap)
                memset(&a->entries[a->n - a->base], 0,
                       sizeof(world_rec));
            a->n = start_n;
            a->cursor = start_cursor;
            goto refuse;
        }
        restored++;
    }

    for (i = 0; i < nrs; i++) rline_scrub(&rs[i]);
    free(rs);
    /* K1 (ADR-0114): the mint resyncs past every world.create id
     * in the restored prefix — a restored world must never collide
     * with a newly minted identity */
    world__resync_mint(a);
    return restored;

refuse:
    for (i = 0; i < nrs; i++) rline_scrub(&rs[i]);
    free(rs);
    return -1;
}
