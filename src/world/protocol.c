/*
 * protocol.c — the world kernel's law L7: the commitment protocol.
 *
 * A machine-side promise is an open→complete/cancel protocol machine
 * (Winograd & Flores, *Understanding Computers and Cognition*,
 * Addison-Wesley, 1986, Ch. 5 — the conversation for action's states).
 * Every step is an entry through the single gate; the completion's
 * justification pointer names the promise it closes, so the closure
 * is a fold of the visible prefix — undo before the completion
 * re-opens the promise, no bookkeeping anywhere.
 */
#include "world_internal.h"

#include <stdio.h>

struct world_protocol {
    world     *a;
    char     *name;
    world_seq  open_seq;   /* the protocol.open entry's seq */
};

/* The handle's promise identity: its open entry's seq (the instant
 * the promise was made — L1's identity discipline applied to the
 * conversation). The checkpoint digest reads it (ADR-0107); the
 * handle itself stays opaque in the public face. */
world_seq world__protocol_open_seq(const world_protocol *p)
{
    return p ? p->open_seq : 0;
}

/* The registry walk the checkpoint digest reads (ADR-0107): the
 * struct stays private to this file (the interactor walk in
 * present.c follows the same discipline). */
size_t world__protocol_count(const world *a)
{
    return a ? a->nproto : 0;
}

const char *world__protocol_name(const world *a, size_t i)
{
    if (!a || i >= a->nproto || !a->protocols[i]) return NULL;
    return a->protocols[i]->name;
}

/* register a handle on the session (shared by open and adopt —
 * ADR-0105): the registry is what the compaction guard walks and
 * what world_close frees. Returns 0 on allocation failure (the
 * handle's fields stay owned by the caller). */
static int register_protocol(world *a, world_protocol *p)
{
    if (a->nproto == a->capproto) {
        size_t ncap = a->capproto ? a->capproto * 2 : 8;
        world_protocol **np =
            (world_protocol **)realloc(a->protocols,
                                      ncap * sizeof(*np));
        if (!np) return 0;
        a->protocols = np;
        a->capproto = ncap;
    }
    a->protocols[a->nproto++] = p;
    return 1;
}

world_protocol *world_protocol_open(world *a, const char *name,
                                  const char *expects)
{
    char payload[256];
    world_protocol *p;
    world_seq s;
    if (!a || !name) return NULL;

    p = (world_protocol *)calloc(1, sizeof(*p));
    if (!p) return NULL;
    p->a = a;
    p->name = world_strdup(name);
    if (!p->name) { free(p); return NULL; }   /* a handle without its
                                              * name is no handle */

    /* the registry FIRST, the ledger LAST: the registry's growth is
     * the one fallible step left before the record, and a refusal must
     * leave the history exactly as it was. (The first draft committed
     * the open record and THEN registered: a refused growth answered
     * NULL with an open promise left in history that no handle could
     * close — the fault battery's "a NULL that lied".) Nothing
     * observes the registry between the two: the commit runs no
     * reader, no settle and no callback. */
    if (!register_protocol(a, p)) {
        free(p->name); free(p); return NULL;
    }
    snprintf(payload, sizeof(payload), "{\"name\":\"%s\",\"kind\":\"%s\"}",
             name, expects ? expects : "");
    s = world__commit(a, "protocol.open", payload, NULL, 0,
                     WORLD_MACHINE, name, NULL, NULL, NULL);
    if (!s) {
        a->protocols[--a->nproto] = NULL;   /* un-registered, un-kept */
        free(p->name); free(p); return NULL;
    }
    p->open_seq = s;
    return p;
}

/* Adoption (ADR-0105): a promise that is already history gets its
 * live handle back — the restored session's continuation path.
 * Restore rebuilds the FOLD (the entries, the closure pointers);
 * adopt re-attaches the CONVERSATION (a handle that answers and
 * closes through the same folds a fresh handle does). */
world_protocol *world_protocol_adopt(world *a, world_seq open_seq)
{
    const world_entry *e;
    const char *v;
    size_t nlen;
    world_protocol *p;
    if (!a) return NULL;
    /* visible history only: the cursor bounds the answer, and a
     * folded promise refuses for free — world_at answers the epoch
     * (kind world.epoch), so the kind check below is the epoch
     * rule (a folded lifecycle is atomic; there is no conversation
     * left to attach) */
    if (open_seq < 1 || open_seq > (world_seq)a->cursor) return NULL;
    e = world_at(a, open_seq);
    if (!e || strcmp(e->kind, "protocol.open") != 0) return NULL;
    /* the name rides the payload (the writer's own shape; the same
     * scanner restore uses for the meta reconstruction). An entry
     * without one is not nameable: the kernel's writers always
     * write it, and a hand-committed open without a name could not
     * close honestly (the closure payload names its promise) */
    v = world__payload_value(e->payload, "name", &nlen);
    if (!v) return NULL;

    p = (world_protocol *)calloc(1, sizeof(*p));
    if (!p) return NULL;
    p->a = a;
    p->name = (char *)malloc(nlen + 1);
    if (!p->name) { free(p); return NULL; }
    memcpy(p->name, v, nlen);
    p->name[nlen] = '\0';
    p->open_seq = open_seq;

    if (!register_protocol(a, p)) {
        free(p->name); free(p); return NULL;
    }
    return p;
}

world_seq world_protocol_complete(world_protocol *p, const char *payload_json)
{
    char stack[192];
    char *payload = stack;
    char *heap = NULL;
    const char *inner = payload_json ? payload_json : "";
    size_t need;
    world_seq s;
    if (!p) return 0;
    /* the epoch rule (ADR-0104): an open entry inside the fold is
     * the guard's proof the promise closed BEFORE the fold — its
     * closure lives in the archive, not the live window, so the
     * closure walk below cannot see it. Refuse here, the same
     * answer a visible closure gives (the promise is done; the
     * atom is the epoch). */
    if (p->open_seq <= (world_seq)p->a->base) return 0;
    if (world__protocol_closed(p->a, p->open_seq)) return 0;

    need = strlen(p->name) + strlen(inner) + 32;
    if (need > sizeof(stack)) {
        heap = (char *)malloc(need);
        if (!heap) return 0;
        payload = heap;
    }
    snprintf(payload, need, "{\"name\":\"%s\",\"payload\":%s}",
             p->name, inner);
    s = world__commit(p->a, "protocol.complete", payload,
                     &p->open_seq, 1, WORLD_MACHINE,
                     p->name, NULL, NULL, NULL);
    free(heap);
    return s;
}

world_seq world_protocol_cancel(world_protocol *p, const char *reason)
{
    char payload[192];
    world_seq s;
    if (!p) return 0;
    /* the epoch rule (ADR-0104), same as complete: a folded open
     * entry is the proof of a folded closure — nothing to cancel */
    if (p->open_seq <= (world_seq)p->a->base) return 0;
    if (world__protocol_closed(p->a, p->open_seq)) return 0;

    snprintf(payload, sizeof(payload), "{\"name\":\"%s\",\"reason\":\"%s\"}",
             p->name, reason ? reason : "");
    s = world__commit(p->a, "protocol.cancel", payload,
                     &p->open_seq, 1, WORLD_MACHINE,
                     p->name, NULL, NULL, NULL);
    return s;
}

bool world_protocol_is_open(const world_protocol *p)
{
    if (!p || !p->a) return false;
    /* a fold of the visible prefix: the promise is open iff its
     * closure entry is not visible (undo re-opens, redo re-closes). */
    if (p->open_seq > (world_seq)p->a->cursor) return false;
    /* the epoch rule (ADR-0104): the compaction guard folds a
     * promise's lifecycle WHOLE — open AND closure inside the
     * window, or neither. An open entry inside the fold is
     * therefore the guard's own proof the promise closed before
     * the fold; the closure walk cannot see it (it lives in the
     * archive), so the answer comes from the invariant. */
    if (p->open_seq <= (world_seq)p->a->base) return false;
    return !world__protocol_closed(p->a, p->open_seq);
}

void world__close_protocol(world *a)
{
    size_t i;
    for (i = 0; i < a->nproto; i++) {
        free(a->protocols[i]->name);
        free(a->protocols[i]);
    }
    free(a->protocols);
    a->protocols = NULL;
    a->nproto = a->capproto = 0;
}

/* ================= law 2, memory: the compaction guard ============ */

/* May the prefix [1..floor] be folded without folding a protocol
 * handle's open entry? The closure-aware rule (ADR-0104, closing
 * the A5 gap ADR-0100 registered): a promise's lifecycle folds
 * WHOLE — the open entry may fold iff the promise is visibly
 * closed AND its closure entry folds with it (closure <= floor).
 * A promise that would fold SPLIT (open inside, closure live) is
 * refused: once the open entry is inside the epoch, the closure
 * walk can no longer see a live closure, and undo could not
 * re-open what the epoch holds atomically — the split state has
 * no honest answer, so it never arises. A still-open promise is
 * refused outright (ADR-0100's stance, kept: completing a promise
 * whose open entry folded would strand the closure's just-pointer
 * at the epoch while the archive holds the real target). */
bool world__protocols_foldable(const world *a, world_seq floor)
{
    size_t i;
    if (!a) return false;
    for (i = 0; i < a->nproto; i++) {
        world_protocol *p = a->protocols[i];
        world_seq s, closure = 0;
        if (p->open_seq <= (world_seq)a->base) continue;  /* already
            * folded WHOLE by a previous fold (the invariant this
            * guard maintains): the lifecycle is atomic inside the
            * epoch, and the scan below must not index before the
            * live window */
        if (p->open_seq > floor) continue;     /* stays live: the
                                                * promise is whole
                                                * in the window */
        /* find the closure entry in the live window: the guard
         * runs pre-fold, so a visible closure is a live record
         * (the old guard's invariant kept every open entry — and
         * therefore every closure above it — above the base) */
        for (s = p->open_seq + 1; s <= (world_seq)a->cursor; s++) {
            const world_entry *e = &a->entries[s - 1 - a->base].pub;
            if (e->njust >= 1 && e->just[0] == p->open_seq &&
                (strcmp(e->kind, "protocol.complete") == 0 ||
                 strcmp(e->kind, "protocol.cancel") == 0)) {
                closure = s;
                break;
            }
        }
        if (!closure) return false;            /* visibly open: the
                                                 * open entry must
                                                 * stay live */
        if (closure > floor) return false;     /* would fold split:
                                                 * the lifecycle is
                                                 * atomic or the
                                                 * fold waits */
    }
    return true;
}
