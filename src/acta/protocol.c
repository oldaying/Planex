/*
 * protocol.c — the Acta kernel's law L7: the commitment protocol.
 *
 * A machine-side promise is an open→complete/cancel protocol machine
 * (Winograd & Flores, *Understanding Computers and Cognition*,
 * Addison-Wesley, 1986, Ch. 5 — the conversation for action's states).
 * Every step is an entry through the single gate; the completion's
 * justification pointer names the promise it closes, so the closure
 * is a fold of the visible prefix — undo before the completion
 * re-opens the promise, no bookkeeping anywhere.
 */
#include "acta_internal.h"

#include <stdio.h>

struct acta_protocol {
    acta     *a;
    char     *name;
    acta_seq  open_seq;   /* the protocol.open entry's seq */
};

acta_protocol *acta_protocol_open(acta *a, const char *name,
                                  const char *expects)
{
    char payload[256];
    acta_protocol *p;
    acta_seq s;
    if (!a || !name) return NULL;

    p = (acta_protocol *)calloc(1, sizeof(*p));
    if (!p) return NULL;
    p->a = a;
    p->name = acta_strdup(name);

    snprintf(payload, sizeof(payload), "{\"name\":\"%s\",\"kind\":\"%s\"}",
             name, expects ? expects : "");
    s = acta__commit(a, "protocol.open", payload, NULL, 0,
                     ACTA_MACHINE, name, NULL, NULL, NULL);
    if (!s) { free(p->name); free(p); return NULL; }
    p->open_seq = s;

    if (a->nproto == a->capproto) {
        size_t ncap = a->capproto ? a->capproto * 2 : 8;
        acta_protocol **np =
            (acta_protocol **)realloc(a->protocols,
                                      ncap * sizeof(*np));
        if (!np) { free(p->name); free(p); return NULL; }
        a->protocols = np;
        a->capproto = ncap;
    }
    a->protocols[a->nproto++] = p;
    return p;
}

acta_seq acta_protocol_complete(acta_protocol *p, const char *payload_json)
{
    char stack[192];
    char *payload = stack;
    char *heap = NULL;
    const char *inner = payload_json ? payload_json : "";
    size_t need;
    acta_seq s;
    if (!p) return 0;
    if (acta__protocol_closed(p->a, p->open_seq)) return 0;

    need = strlen(p->name) + strlen(inner) + 32;
    if (need > sizeof(stack)) {
        heap = (char *)malloc(need);
        if (!heap) return 0;
        payload = heap;
    }
    snprintf(payload, need, "{\"name\":\"%s\",\"payload\":%s}",
             p->name, inner);
    s = acta__commit(p->a, "protocol.complete", payload,
                     &p->open_seq, 1, ACTA_MACHINE,
                     p->name, NULL, NULL, NULL);
    free(heap);
    return s;
}

acta_seq acta_protocol_cancel(acta_protocol *p, const char *reason)
{
    char payload[192];
    acta_seq s;
    if (!p) return 0;
    if (acta__protocol_closed(p->a, p->open_seq)) return 0;

    snprintf(payload, sizeof(payload), "{\"name\":\"%s\",\"reason\":\"%s\"}",
             p->name, reason ? reason : "");
    s = acta__commit(p->a, "protocol.cancel", payload,
                     &p->open_seq, 1, ACTA_MACHINE,
                     p->name, NULL, NULL, NULL);
    return s;
}

bool acta_protocol_is_open(const acta_protocol *p)
{
    if (!p || !p->a) return false;
    /* a fold of the visible prefix: the promise is open iff its
     * closure entry is not visible (undo re-opens, redo re-closes). */
    if (p->open_seq > (acta_seq)p->a->cursor) return false;
    return !acta__protocol_closed(p->a, p->open_seq);
}

void acta__close_protocol(acta *a)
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
 * handle's open entry? A promise's openness is a fold of the visible
 * prefix (L7); an open entry inside the epoch cannot be cited by a
 * live closure the way a live open entry can — v1 forbids the fold
 * entirely (conservative by design: protocols are session-scoped,
 * ADR-0100's registered stance). */
bool acta__protocols_foldable(const acta *a, acta_seq floor)
{
    size_t i;
    if (!a) return false;
    for (i = 0; i < a->nproto; i++)
        if (a->protocols[i]->open_seq <= floor) return false;
    return true;
}
