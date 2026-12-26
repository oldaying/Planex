/*
 * a11y.c - Accessibility layer implementation (Stage 16)
 *
 * Stage 16 provides the cross-platform API and a logging fallback.
 * Platform-specific implementations (AT-SPI2, UIA, AXUIElement)
 * are stubbed — they compile on all platforms but are no-ops
 * on Linux (no D-Bus dependency) and log to stderr everywhere.
 *
 * This is intentional: full AT-SPI2 requires libatspi + D-Bus
 * (heavy deps), full UIA requires COM + UiaProvider (complex),
 * full AXUIElement requires NSObject + NSAccessibility protocol.
 * Each is 200-500 LOC of platform glue.
 *
 * What this stage achieves:
 * - Defines the API that demos and apps can call unconditionally
 * - Provides a logging fallback for development/debugging
 * - Shows the integration points for future stages
 *
 * Future: each platform can add #ifdef-guarded real implementations
 * without changing the API.
 */
#define _POSIX_C_SOURCE 200809L
#include "planex/a11y.h"
#include "present_internal.h"   /* plane 3 (ADR-0094): px__band for the M5 serializer */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct px_a11y {
    px_window*     window;
    px_a11y_role   role;
    char           name[128];
    char           value[128];
    unsigned       state;
    bool           verbose;   /* log to stderr when true */

    /* v0.6: bounded announcement ring — the queryable half of the
     * channel. Every px_a11y_announce / px_a11y_focus appends here
     * (focused role/name context + message) whether or not verbose
     * logging is on. Tests assert on this; future platform bridges
     * drain it. */
    char           announcements[PX_A11Y_ANNOUNCE_CAPACITY][PX_A11Y_ANNOUNCE_MAX];
    int            ann_head;   /* next write index */
    int            ann_count;  /* retained count (<= capacity) */
};

static const char* const k_role_names[] = {
    "none", "window", "button", "text", "checkbox", "radio",
    "slider", "combobox", "list", "list_item",
    "progress_bar", "text_input",
};

const char* px_a11y_role_str(px_a11y_role role) {
    int n = sizeof(k_role_names) / sizeof(k_role_names[0]);
    if ((int)role < 0 || (int)role >= n) return "?";
    return k_role_names[role];
}

/* ============================================================
 * Lifecycle
 * ============================================================ */

px_a11y* px_a11y_new(px_window* w) {
    px_a11y* a = (px_a11y*)calloc(1, sizeof(px_a11y));
    if (!a) return NULL;
    a->window  = w;
    a->role    = PX_A11Y_ROLE_NONE;
    a->state   = 0;
    a->verbose = true;  /* log during development; can be disabled later */
    a->name[0]  = 0;
    a->value[0] = 0;
    a->ann_head = 0;
    a->ann_count = 0;
    return a;
}

void px_a11y_free(px_a11y* a) {
    free(a);
}

/* ============================================================
 * Properties
 * ============================================================ */

void px_a11y_set_role(px_a11y* a, px_a11y_role role) {
    if (!a) return;
    if (a->role != role) {
        a->role = role;
        if (a->verbose) {
            fprintf(stderr, "[a11y] role=%s\n", px_a11y_role_str(role));
        }
    }
}

void px_a11y_set_name(px_a11y* a, const char* name) {
    if (!a || !name) return;
    if (strcmp(a->name, name) != 0) {
        strncpy(a->name, name, sizeof(a->name) - 1);
        a->name[sizeof(a->name) - 1] = 0;
        if (a->verbose) {
            fprintf(stderr, "[a11y] name=\"%s\"\n", a->name);
        }
    }
}

void px_a11y_set_value(px_a11y* a, const char* value) {
    if (!a || !value) return;
    if (strcmp(a->value, value) != 0) {
        strncpy(a->value, value, sizeof(a->value) - 1);
        a->value[sizeof(a->value) - 1] = 0;
        if (a->verbose) {
            fprintf(stderr, "[a11y] value=\"%s\"\n", a->value);
        }
    }
}

void px_a11y_set_value_estimate(px_a11y* a, const px_estimate* e) {
    /* Denotate through the estimate's schema (kind default when the
     * schema has no custom print). A NULL estimate clears the value. */
    if (!e) {
        px_a11y_set_value(a, NULL);
        return;
    }
    char buf[128];
    px_estimate_describe(e, buf, sizeof(buf));
    px_a11y_set_value(a, buf);
}

void px_a11y_set_state(px_a11y* a, unsigned state) {
    if (!a) return;
    if (a->state != state) {
        a->state = state;
        if (a->verbose) {
            fprintf(stderr, "[a11y] state=");
            if (state & PX_A11Y_STATE_ENABLED)  fprintf(stderr, "enabled ");
            if (state & PX_A11Y_STATE_FOCUSED)   fprintf(stderr, "focused ");
            if (state & PX_A11Y_STATE_CHECKED)   fprintf(stderr, "checked ");
            if (state & PX_A11Y_STATE_PRESSED)   fprintf(stderr, "pressed ");
            if (state & PX_A11Y_STATE_EXPANDED)  fprintf(stderr, "expanded ");
            if (state & PX_A11Y_STATE_SELECTED)  fprintf(stderr, "selected ");
            if (state & PX_A11Y_STATE_DRAGGABLE) fprintf(stderr, "draggable ");
            if (state & PX_A11Y_STATE_SCROLLABLE) fprintf(stderr, "scrollable ");
            fprintf(stderr, "\n");
        }
    }
}

/* ============================================================
 * v0.6: Query side (assertable a11y channel)
 * ============================================================ */

px_a11y_role px_a11y_get_role(const px_a11y* a) {
    return a ? a->role : PX_A11Y_ROLE_NONE;
}

const char* px_a11y_get_name(const px_a11y* a) {
    return a ? a->name : NULL;
}

const char* px_a11y_get_value(const px_a11y* a) {
    return a ? a->value : NULL;
}

unsigned px_a11y_get_state(const px_a11y* a) {
    return a ? a->state : 0;
}

void px_a11y_set_verbose(px_a11y* a, bool verbose) {
    if (a) a->verbose = verbose;
}

bool px_a11y_is_verbose(const px_a11y* a) {
    return a ? a->verbose : false;
}

/* Append to the announcement ring (always — the query side must not
 * depend on the logging switch). */
static void ann_push(px_a11y* a, const char* message) {
    if (!a || !message) return;
    char* slot = a->announcements[a->ann_head];
    strncpy(slot, message, sizeof(a->announcements[0]) - 1);
    slot[sizeof(a->announcements[0]) - 1] = 0;
    a->ann_head = (a->ann_head + 1) % PX_A11Y_ANNOUNCE_CAPACITY;
    if (a->ann_count < PX_A11Y_ANNOUNCE_CAPACITY) a->ann_count++;
}

int px_a11y_announcement_count(const px_a11y* a) {
    return a ? a->ann_count : 0;
}

const char* px_a11y_announcement(const px_a11y* a, int i) {
    if (!a || i < 0 || i >= a->ann_count) return NULL;
    /* i = 0 is the oldest retained entry. When the ring has wrapped,
     * ann_head points at the oldest; before wrapping, index 0 is. */
    int start = (a->ann_count >= PX_A11Y_ANNOUNCE_CAPACITY)
                  ? a->ann_head : 0;
    return a->announcements[(start + i) % PX_A11Y_ANNOUNCE_CAPACITY];
}

/* ============================================================
 * Actions
 * ============================================================ */

void px_a11y_announce(px_a11y* a, const char* message) {
    if (!a || !message) return;
    if (a->verbose) {
        fprintf(stderr, "[a11y] announce: \"%s\"\n", message);
    }
    ann_push(a, message);

    /* ============================================================
     * Platform-specific announce implementations
     * (future: uncomment when deps are available)
     * ============================================================ */

#if 0 /* AT-SPI2 on Linux — needs libatspi + D-Bus */
    /* AtspiAccessible* accessible = ...;
     * atspi_accessible_set_description(accessible, message, NULL);
     * atspi_text_set_caret_offset(ATSPI_TEXT(accessible), 0, NULL);
     */
#endif

#if 0 /* UIA on Windows — needs COM + UIAutomationProvider.h */
    /* UiaRaiseAutomationEvent(peer, UIA_Text_TextChangedEventId);
     */
#endif

#if 0 /* NSAccessibility on macOS — needs Cocoa */
    /* NSAccessibilityPostNotification(window, NSAccessibilityAnnouncementRequestedNotification,
     *   @{NSAccessibilityAnnouncementKey: [NSString stringWithUTF8String:message]});
     */
#endif
}

void px_a11y_focus(px_a11y* a) {
    if (!a) return;
    if (a->verbose) {
        fprintf(stderr, "[a11y] focus: role=%s name=\"%s\"\n",
                px_a11y_role_str(a->role), a->name);
    }
    /* v0.6: focus is also an announcement-grade event on the query
     * side — tests can assert focus moved without parsing stderr. */
    char buf[PX_A11Y_ANNOUNCE_MAX];
    snprintf(buf, sizeof(buf), "focus: role=%s name=\"%s\"",
             px_a11y_role_str(a->role), a->name);
    ann_push(a, buf);

    /* Platform-specific focus implementations would go here,
     * similar to px_a11y_announce above. */
}

/* ============================================================
 * M5 (ADR-0095): the channel serializer — one presentation tree,
 * three channels
 *
 * One render function for the a11y node's typed presentation. The
 * a11y ring, the audit band, and the test view all drink the SAME
 * bytes, so the channels cannot drift. (The a11y channel is also
 * a presentation channel: the screen reader reads the same tree
 * the framebuffer renders.)
 * ============================================================ */

size_t px_a11y_serialize(const px_a11y* a, char* buf, size_t len) {
    if (!a) {
        if (buf && len) buf[0] = 0;
        return 0;
    }

    /* State flags render as the same space-separated token list the
     * verbose log prints — one vocabulary, two outputs. */
    char st[128];
    size_t sw = 0;
    static const struct { unsigned bit; const char* tok; } k_states[] = {
        { PX_A11Y_STATE_ENABLED,  "enabled"  },
        { PX_A11Y_STATE_FOCUSED,  "focused"  },
        { PX_A11Y_STATE_CHECKED,  "checked"  },
        { PX_A11Y_STATE_PRESSED,  "pressed"  },
        { PX_A11Y_STATE_EXPANDED, "expanded" },
        { PX_A11Y_STATE_SELECTED, "selected" },
        { PX_A11Y_STATE_DRAGGABLE,"draggable"},
        { PX_A11Y_STATE_SCROLLABLE,"scrollable"},
    };
    for (size_t i = 0; i < sizeof k_states / sizeof k_states[0]; i++) {
        if (a->state & k_states[i].bit) {
            int n = snprintf(st + sw, sizeof st - sw, "%s%s",
                             sw ? " " : "", k_states[i].tok);
            if (n < 0) break;
            sw += (size_t)n;
            if (sw >= sizeof st) { sw = sizeof st - 1; break; }
        }
    }
    if (!sw) { st[0] = 0; snprintf(st, sizeof st, "none"); sw = 4; }

    /* Measure pass first (buf NULL or short): snprintf's own count. */
    size_t need = (size_t)snprintf(NULL, 0,
        "{\"role\":\"%s\",\"name\":\"%s\",\"value\":\"%s\",\"state\":\"%s\"}",
        px_a11y_role_str(a->role),
        a->name[0] ? a->name : "",
        a->value[0] ? a->value : "",
        st);
    if (buf && len) {
        snprintf(buf, len,
            "{\"role\":\"%s\",\"name\":\"%s\",\"value\":\"%s\",\"state\":\"%s\"}",
            px_a11y_role_str(a->role),
            a->name[0] ? a->name : "",
            a->value[0] ? a->value : "",
            st);
    }
    return need;
}

void px_a11y_serialize_to_channels(px_a11y* a) {
    if (!a) return;

    char payload[PX_A11Y_ANNOUNCE_MAX];
    size_t need = px_a11y_serialize(a, payload, sizeof payload);

    /* Channel 1 — the a11y ring: the same bounded slot discipline
     * as announce/focus; what a future platform bridge drains. */
    if (need >= sizeof payload) {
        /* Over-long presentations clamp at the slot bound (same
         * contract as ann_push's strncpy clamp). */
    }
    ann_push(a, payload);

    /* Channel 2 — the audit band: one present.a11y entry, the kind
     * contract every fold already speaks. The presentation IS the
     * entry: the a11y snapshot is not a side-channel log anymore,
     * it is ledger-referable data. */
    v6_tape_append(px__band(), "present.a11y", payload, NULL, 0,
                   V6_ACTOR_MACHINE);
    /* Channel 3 — the caller: `payload` is returned by value via
     * px_a11y_serialize; tests assert on the exact same bytes the
     * other two channels drank. */
}

/* ============================================================
 * Integration points for future stages
 *
 * To implement real accessibility:
 *
 * X11 (AT-SPI2):
 *   - Link: -latspi
 *   - Create AtspiAccessible root for the window
 *   - Implement AtspiComponent interface for hit testing
 *   - Call atspi_accessible_set_name/description/role
 *   - Estimated: 300 LOC
 *
 * Win32 (UI Automation):
 *   - Link: -luiautomationcore
 *   - Implement IRawElementProviderSimple
 * *   - Override UiaReturnRawElementProvider in wndproc
 *   - Estimated: 400 LOC
 *
 * Cocoa (NSAccessibility):
 *   - No extra link needed
 *   - Implement accessibilityRole/Title/Value on PlanexView
 *   - Call NSAccessibilityPostNotification on changes
 *   - Estimated: 200 LOC
 * ============================================================ */
