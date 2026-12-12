/*
 * test_window_title.c — v0.10 (ADR-0068) runtime-title surface test
 *
 * Platform-invariant legs (run on ANY backend; headless in CI):
 * set/get round-trip, creation-title initial value, NULL/empty
 * guards, overwrite, UTF-8 storage, read-pointer identity across
 * set (the zero-copy contract: the pointer changes per set, is
 * stable between sets).
 *
 * The X11 dual-card leg (both WM_NAME and _NET_WM_NAME updated) has
 * its own Xvfb probe — see this file's header note: the probe lives
 * as the ADR-0068 executable spec (same pattern as ADR-0066's).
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
    printf("== runtime title surface (v0.10, ADR-0068) ==\n");

    px_window* w = px_window_new(320, 200, "initial-title");
    CHECK(w != NULL, "window_new with title");

    /* --- creation title is the initial value --- */
    const char* t0 = px_window_title(w);
    CHECK(t0 && strcmp(t0, "initial-title") == 0, "creation title is initial value");

    /* --- NULL window guards --- */
    CHECK(px_window_set_title(NULL, "x") == -1, "set_title NULL window rc=-1");
    CHECK(px_window_title(NULL) == NULL, "title NULL window returns NULL");

    /* --- set/get round-trip + UTF-8 --- */
    CHECK(px_window_set_title(w, "第二步 标题") == 0, "set_title utf8 rc=0");
    const char* t1 = px_window_title(w);
    CHECK(t1 && strcmp(t1, "第二步 标题") == 0, "get round-trip utf8");
    CHECK(t1 != t0, "read pointer changed after set (fresh storage)");

    /* --- pointer stable between sets (zero-copy contract) --- */
    const char* t1_again = px_window_title(w);
    CHECK(t1_again == t1, "read pointer stable between sets");

    /* --- overwrite --- */
    CHECK(px_window_set_title(w, "third") == 0, "overwrite rc=0");
    const char* t2 = px_window_title(w);
    CHECK(t2 && strcmp(t2, "third") == 0 && t2 != t1, "overwrite replaces (new storage)");

    /* --- guards: NULL / empty are errors --- */
    CHECK(px_window_set_title(w, NULL) == -1, "set_title NULL text rc=-1");
    CHECK(px_window_set_title(w, "") == -1, "set_title empty text rc=-1");

    /* --- long title survives (allocation path) --- */
    char big[600];
    for (int i = 0; i < 599; i++) big[i] = 'A' + (i % 26);
    big[599] = 0;
    CHECK(px_window_set_title(w, big) == 0, "599-char title rc=0");
    const char* tb = px_window_title(w);
    CHECK(tb && strlen(tb) == 599, "599-char title round-trip");

    /* --- no-title creation defaults to "" --- */
    px_window* w2 = px_window_new(100, 80, NULL);
    CHECK(w2 != NULL, "window_new NULL title");
    const char* tn = px_window_title(w2);
    CHECK(tn && tn[0] == 0, "NULL creation title reads as \"\"");

    px_window_free(w2);
    px_window_free(w);

    printf("== runtime title: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
