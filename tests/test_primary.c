/*
 * test_primary.c — v0.10.1 (ADR-0076) PRIMARY-selection surface test
 *
 * Runs everywhere the suite matrix runs (headless in CI, X11 under a
 * WM when DISPLAY exists — the X11 rung additionally exercises real
 * selection ownership; CI's headless rung is this suite's floor).
 *
 * Legs:
 *   PR1 round-trip: set → get returns the exact bytes.
 *   PR2 NULL guards: set(NULL text) -1; get/set/owner(NULL window)
 *      refuse without crashing.
 *   PR3 is_owner: false before any set; true after set.
 *   PR4 independence: setting PRIMARY does not disturb a CLIPBOARD
 *      copy (and vice versa) — the two selections are separate state.
 *   PR5 overwrite: a second set replaces the first (get reflects it).
 *   PR6 clear-by-empty: set("") is legal; get returns "" not NULL.
 *   PR7 utf8: multibyte content round-trips byte-exact.
 */
#include "planex/planex.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond, name) do { \
    if (cond) printf("  PASS %s\n", name); \
    else { printf("  FAIL %s\n", name); failures++; } \
} while (0)

int main(void) {
    printf("== PRIMARY selection surface (v0.10.1, ADR-0076) ==\n");

    px_window* w = px_window_new(320, 200, "primary-test");
    CHECK(w != NULL, "window_new");
    if (!w) {
        printf("== primary: FAIL (%d failures) ==\n", failures ? failures : 1);
        return 1;
    }

    /* --- PR2: guards first (a fresh window owns nothing) --- */
    CHECK(px_window_clipboard_is_owner(w) == false, "PR2 fresh: not clipboard owner");
    CHECK(px_window_primary_is_owner(w) == false, "PR2 fresh: not primary owner");
    CHECK(px_window_primary_get_text(w) == NULL, "PR2 fresh: get is NULL");
    CHECK(px_window_primary_set_text(w, NULL) == -1, "PR2 NULL text → -1");
    CHECK(px_window_primary_set_text(NULL, "x") == -1, "PR2 NULL window → -1");
    CHECK(px_window_primary_get_text(NULL) == NULL, "PR2 get(NULL window) NULL");
    CHECK(px_window_primary_is_owner(NULL) == false, "PR2 owner(NULL window) false");

    /* --- PR1/PR3: round-trip + ownership --- */
    CHECK(px_window_primary_set_text(w, "highlight me") == 0, "PR1 set rc=0");
    char* got = px_window_primary_get_text(w);
    CHECK(got && strcmp(got, "highlight me") == 0, "PR1 round-trip exact bytes");
    free(got);
    CHECK(px_window_primary_is_owner(w) == true, "PR3 owner after set");

    /* --- PR4: independence both directions --- */
    CHECK(px_window_clipboard_set_text(w, "clipboard copy") == 0, "PR4 clipboard set");
    got = px_window_primary_get_text(w);
    CHECK(got && strcmp(got, "highlight me") == 0, "PR4 primary undisturbed by clipboard set");
    free(got);
    got = px_window_clipboard_get_text(w);
    CHECK(got && strcmp(got, "clipboard copy") == 0, "PR4 clipboard undisturbed by primary");
    free(got);

    /* --- PR5: overwrite --- */
    CHECK(px_window_primary_set_text(w, "second highlight") == 0, "PR5 overwrite rc=0");
    got = px_window_primary_get_text(w);
    CHECK(got && strcmp(got, "second highlight") == 0, "PR5 get reflects overwrite");
    free(got);

    /* --- PR6: empty is a legal clear --- */
    CHECK(px_window_primary_set_text(w, "") == 0, "PR6 empty set rc=0");
    got = px_window_primary_get_text(w);
    CHECK(got && got[0] == 0, "PR6 get returns \"\" not NULL");
    free(got);

    /* --- PR7: multibyte --- */
    const char* mb = "选择文本 — 中间键点击";
    CHECK(px_window_primary_set_text(w, mb) == 0, "PR7 utf8 set rc=0");
    got = px_window_primary_get_text(w);
    CHECK(got && strcmp(got, mb) == 0, "PR7 utf8 round-trip byte-exact");
    free(got);

    px_window_free(w);
    printf("== PRIMARY selection: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
