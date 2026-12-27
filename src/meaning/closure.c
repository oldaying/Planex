/* closure.c — split out of planex_surface.c (ADR-0092); PLANE 2 · MEANING: this file owns acts → structure — pure folds, no clock, no I/O
 * (ADR-0094). The section banner below is the monolith's
 * port-of-origin citation, carried over verbatim. */
#include "meaning_internal.h"  /* plane 2 (ADR-0094) */
#include "act_internal.h"    /* px_strdup shim (ADR-0092) */
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* ============================================================
 * §3 Closure — ports src/closure.c (battery D-laws, gate 3's
 * lifecycle state machine as session-types dual arm). Trigger is
 * THE canonical move: the band's entry is the trigger record.
 * ============================================================ */

struct px_closure {
    char*            goal;
    px_intent_kind   intent_kind;
    px_action_fn     action;
    px_eval_fn       evaluation;
    void*            user;
    px_intent        last_intent;
    void*            last_payload;
    bool             last_evaluated;
    char             feedback[256];
    px_closure_status status;
    px_graph*         undo_graph;
    bool              warned_no_graph;
    px_perlocution_kind perlocution_kind;
    char                perlocution_text[256];
};

typedef struct px_clo_node {
    px_closure*         c;
    struct px_clo_node* next;
} px_clo_node;

static px_clo_node* g_closures = NULL;

bool px_is_closure(const void* node) {
    if (!node) return false;
    for (px_clo_node* n = g_closures; n; n = n->next) {
        if ((const void*)n->c == node) return true;
    }
    return false;
}

static const char* const k_intent_names[] = {
    "ASSERT", "REQUEST", "PROMISE", "DECLARE", "EXPRESS", "COUNT",
};

static const char* const k_status_names[] = {
    "IDLE", "RUNNING", "DONE", "FAILED",
};

px_closure* px_closure_new(
    const char*      goal,
    px_intent_kind   intent_kind,
    px_action_fn     action,
    px_eval_fn       evaluation,
    void*            user) {

    if (!goal) return NULL;
    if (intent_kind < 0 || intent_kind >= PX_INTENT_COUNT) return NULL;

    px_closure* c = (px_closure*)calloc(1, sizeof(px_closure));
    if (!c) return NULL;

    c->goal = px_strdup(goal);
    if (!c->goal) {
        free(c);
        return NULL;
    }
    c->intent_kind = intent_kind;
    c->action      = action;
    c->evaluation  = evaluation;
    c->user        = user;
    c->last_payload = NULL;
    c->last_evaluated = false;
    c->undo_graph  = NULL;

    px_clo_node* node = (px_clo_node*)calloc(1, sizeof(px_clo_node));
    if (!node) {
        free(c->goal);
        free(c);
        return NULL;
    }
    node->c = c;
    node->next = g_closures;
    g_closures = node;
    return c;
}

px_closure* px_closure_new_with_graph(
    const char*      goal,
    px_intent_kind   intent_kind,
    px_action_fn     action,
    px_eval_fn       evaluation,
    void*            user,
    px_graph*        graph) {

    px_closure* c = px_closure_new(goal, intent_kind, action,
                                   evaluation, user);
    if (!c) return NULL;
    c->undo_graph = graph;
    return c;
}

void px_closure_bind_graph(px_closure* c, px_graph* g) {
    if (c) c->undo_graph = g;
}

void px_closure_free(px_closure* c) {
    if (!c) return;
    px_clo_node** pp = &g_closures;
    while (*pp) {
        if ((*pp)->c == c) {
            px_clo_node* dead = *pp;
            *pp = dead->next;
            free(dead);
            break;
        }
        pp = &((*pp)->next);
    }
    free(c->goal);
    free(c->last_payload);
    free(c);
}

void px_closure_trigger(px_closure* c, void* payload, size_t size) {
    if (!c) return;

    free(c->last_payload);
    c->last_payload = NULL;

    c->last_intent.kind         = c->intent_kind;
    c->last_intent.payload_size = size;

    if (size > 0 && payload) {
        c->last_payload = malloc(size);
        if (c->last_payload) {
            memcpy(c->last_payload, payload, size);
            c->last_intent.payload = c->last_payload;
        } else {
            c->last_intent.payload = NULL;
            c->last_intent.payload_size = 0;
        }
    } else {
        c->last_intent.payload = NULL;
        c->last_intent.payload_size = 0;
    }

    /* THE BAND RECORD: the trigger itself — the canonical move the
     * whole band shape exists for. Every closure firing is an entry. */
    {
        char payload_out[96];
        snprintf(payload_out, sizeof payload_out,
                         "{\"goal\":\"%.32s\",\"kind\":%d,\"sz\":%zu}",
                         c->goal ? c->goal : "", (int)c->intent_kind, size);
        px_tape_append(px__band(), "closure.trigger", payload_out, NULL,
                       0, PX_TAPE_ACTOR_HUMAN);
    }

    if (px_undo_is_enabled() && c->undo_graph) {
        px_undo_record(c->undo_graph, c);
    } else if (px_undo_is_enabled() && !c->undo_graph && !c->warned_no_graph) {
        fprintf(stderr,
                "[planex] warning: undo is enabled but closure \"%s\" has no "
                "bound graph — undo will not record this closure. "
                "Call px_closure_bind_graph(c, g) before triggering.\n",
                c->goal ? c->goal : "(unnamed)");
        c->warned_no_graph = true;
    }

    if (c->action) {
        c->action(c->last_intent, c->user);
    }

    if (c->evaluation) {
        c->last_evaluated = c->evaluation(c->user);
        if (!c->last_evaluated) {
            c->status = PX_CLOSURE_FAILED;
            snprintf(c->feedback, sizeof(c->feedback),
                     "evaluation failed: goal \"%s\" not achieved",
                     c->goal ? c->goal : "(unnamed)");
        } else {
            if (c->status == PX_CLOSURE_IDLE || c->status == PX_CLOSURE_RUNNING) {
                c->status = PX_CLOSURE_DONE;
                if (c->feedback[0] == 0) {
                    snprintf(c->feedback, sizeof(c->feedback),
                             "goal \"%s\" achieved",
                             c->goal ? c->goal : "(unnamed)");
                }
            }
        }
    } else {
        c->last_evaluated = false;
    }
}

px_intent px_closure_last_intent(const px_closure* c) {
    if (!c) {
        px_intent empty = { 0, NULL, 0 };
        return empty;
    }
    return c->last_intent;
}

/* M5 pilot (ADR-0095 Leg C): the typed-command record needs to name
 * what was invoked — the goal is the closure's human-readable identity.
 * Read-only accessor, no state. */
const char* px_closure_goal(const px_closure* c) {
    return c ? c->goal : NULL;
}

void px_closure_replay(px_closure* c, px_intent intent) {
    if (!c) return;
    void* payload_copy = NULL;
    if (intent.payload && intent.payload_size > 0) {
        payload_copy = malloc(intent.payload_size);
        if (payload_copy) {
            memcpy(payload_copy, intent.payload, intent.payload_size);
        }
    }
    px_closure_trigger(c, payload_copy, intent.payload_size);
    free(payload_copy);
}

bool px_closure_evaluated(const px_closure* c) {
    return c ? c->last_evaluated : false;
}

void px_closure_set_feedback(px_closure* c, const char* text) {
    if (!c || !text) return;
    strncpy(c->feedback, text, sizeof(c->feedback) - 1);
    c->feedback[sizeof(c->feedback) - 1] = 0;
}

const char* px_closure_feedback(const px_closure* c) {
    return c ? c->feedback : "";
}

void px_closure_promise(px_closure* c, const char* message) {
    if (!c) return;
    c->status = PX_CLOSURE_RUNNING;
    if (message) {
        strncpy(c->feedback, message, sizeof(c->feedback) - 1);
        c->feedback[sizeof(c->feedback) - 1] = 0;
    }

    /* M7 (ADR-0095): the commitment protocol's transitions are entries —
     * the machine's protocol position is ledger-referable state, not a
     * scattered boolean (the conversation-for-action loop: open →
     * complete/cancel, each move attested). Machine actor: the
     * commitment is the machine's act. */
    {
        char payload[128];
        snprintf(payload, sizeof payload,
                 "{\"goal\":\"%.32s\",\"phase\":\"open\",\"msg\":\"%.48s\"}",
                 c->goal ? c->goal : "",
                 message ? message : "");
        px_tape_append(px__band(), "protocol.promise", payload, NULL, 0,
                       PX_TAPE_ACTOR_MACHINE);
    }
}

void px_closure_declare(px_closure* c, const char* message) {
    if (!c) return;
    c->status = PX_CLOSURE_DONE;
    if (message) {
        strncpy(c->feedback, message, sizeof(c->feedback) - 1);
        c->feedback[sizeof(c->feedback) - 1] = 0;
    }

    /* M7: the complete transition (see px_closure_promise). */
    {
        char payload[128];
        snprintf(payload, sizeof payload,
                 "{\"goal\":\"%.32s\",\"phase\":\"complete\",\"msg\":\"%.48s\"}",
                 c->goal ? c->goal : "",
                 message ? message : "");
        px_tape_append(px__band(), "protocol.declare", payload, NULL, 0,
                       PX_TAPE_ACTOR_MACHINE);
    }
}

void px_closure_fail(px_closure* c, const char* message) {
    if (!c) return;
    c->status = PX_CLOSURE_FAILED;
    if (message) {
        strncpy(c->feedback, message, sizeof(c->feedback) - 1);
        c->feedback[sizeof(c->feedback) - 1] = 0;
    }

    /* M7: the cancel transition (see px_closure_promise). */
    {
        char payload[128];
        snprintf(payload, sizeof payload,
                 "{\"goal\":\"%.32s\",\"phase\":\"cancel\",\"msg\":\"%.48s\"}",
                 c->goal ? c->goal : "",
                 message ? message : "");
        px_tape_append(px__band(), "protocol.fail", payload, NULL, 0,
                       PX_TAPE_ACTOR_MACHINE);
    }
}

px_closure_status px_closure_get_status(const px_closure* c) {
    return c ? c->status : PX_CLOSURE_IDLE;
}

const char* px_closure_status_str(px_closure_status s) {
    int n = (int)(sizeof(k_status_names) / sizeof(k_status_names[0]));
    if ((int)s < 0 || (int)s >= n) return "?";
    return k_status_names[s];
}

const char* px_intent_kind_str(px_intent_kind k) {
    if (k < 0 || k >= PX_INTENT_COUNT) return "?";
    return k_intent_names[k];
}

void px_closure_set_perlocution(px_closure* c,
                                  px_perlocution_kind kind,
                                  const char* outcome_text) {
    if (!c) return;
    c->perlocution_kind = kind;
    if (outcome_text) {
        strncpy(c->perlocution_text, outcome_text,
                sizeof(c->perlocution_text) - 1);
        c->perlocution_text[sizeof(c->perlocution_text) - 1] = 0;
    }
}

px_perlocution_kind px_closure_perlocution_kind(const px_closure* c) {
    return c ? c->perlocution_kind : PX_PERLOC_UNSPECIFIED;
}

const char* px_closure_perlocution_text(const px_closure* c) {
    return c ? c->perlocution_text : "";
}

static const char* const k_perloc_names[] = {
    "UNSPECIFIED", "INFORM", "PERSUADE", "REASSURE",
    "ALERT", "FRUSTRATE", "SURPRISE",
};

const char* px_perlocution_kind_str(px_perlocution_kind k) {
    int n = (int)(sizeof(k_perloc_names) / sizeof(k_perloc_names[0]));
    if ((int)k < 0 || (int)k >= n) return "?";
    return k_perloc_names[k];
}
