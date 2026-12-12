/*
 * test_clipboard.c — v0.10 (ADR-0064) clipboard surface test
 *
 * Runs on the headless backend in CI (the in-process box: set/get
 * round-trip, empty-string clear, is_owner, NULL/empty semantics,
 * UTF-8 multibyte, overwrite). On a REAL backend (x11 under Xvfb,
 * win32, cocoa) the same binary exercises the platform path —
 * set/get round-trip is the platform-invariant part of the contract;
 * the X11 SelectionClear/SelectionRequest server legs are NOT
 * coverable from a single process and stay on the audit's honest
 * "needs a second process" list.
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
    printf("== clipboard surface (v0.10, ADR-0064) ==\n");

    px_window* w = px_window_new(320, 200, "clipboard-test");
    CHECK(w != NULL, "window_new");

    /* --- set/get round-trip (ASCII) --- */
    int rc = px_window_clipboard_set_text(w, "hello planex");
    CHECK(rc == 0, "set_text ascii rc=0");
    char* t = px_window_clipboard_get_text(w);
    CHECK(t && strcmp(t, "hello planex") == 0, "get_text round-trip ascii");
    free(t);

    /* --- is_owner after set --- */
    CHECK(px_window_clipboard_is_owner(w) == true, "is_owner true after set");

    /* --- UTF-8 multibyte (CJK + combining) --- */
    rc = px_window_clipboard_set_text(w, "剪贴板文本第10版");
    CHECK(rc == 0, "set_text utf8 rc=0");
    t = px_window_clipboard_get_text(w);
    CHECK(t && strcmp(t, "剪贴板文本第10版") == 0, "get_text round-trip utf8");
    free(t);

    /* --- overwrite replaces --- */
    px_window_clipboard_set_text(w, "second");
    t = px_window_clipboard_get_text(w);
    CHECK(t && strcmp(t, "second") == 0, "overwrite replaces content");
    free(t);

    /* --- empty string = legal clear --- */
    rc = px_window_clipboard_set_text(w, "");
    CHECK(rc == 0, "set_text empty rc=0 (clear is legal)");
    t = px_window_clipboard_get_text(w);
    /* headless: empty box → NULL; X11/Win32: "" or NULL — both pass */
    CHECK(t == NULL || t[0] == 0, "after clear, get is empty-or-NULL");

    /* --- NULL text is an error, not a crash --- */
    rc = px_window_clipboard_set_text(w, NULL);
    CHECK(rc == -1, "set_text NULL rc=-1");

    /* --- NULL window is an error, not a crash --- */
    CHECK(px_window_clipboard_set_text(NULL, "x") == -1, "set_text NULL window rc=-1");
    char* null_get = px_window_clipboard_get_text(NULL);
    CHECK(null_get == NULL, "get_text NULL window returns NULL");
    free(null_get);
    CHECK(px_window_clipboard_is_owner(NULL) == false, "is_owner NULL window false");

    /* --- second window: same-process interop (the CI-verifiable
     *     cross-window story on headless; on X11 two windows of the
     *     same process hit the same selection path as cross-process) --- */
    px_window* w2 = px_window_new(320, 200, "clipboard-test-2");
    CHECK(w2 != NULL, "second window_new");
    px_window_clipboard_set_text(w, "from w1");
    t = px_window_clipboard_get_text(w2);
    CHECK(t && strcmp(t, "from w1") == 0, "cross-window paste sees copy");
    free(t);
    CHECK(px_window_clipboard_is_owner(w) == true,  "w1 owns after copy");
    CHECK(px_window_clipboard_is_owner(w2) == false, "w2 does not own");
    px_window_clipboard_set_text(w2, "from w2");
    t = px_window_clipboard_get_text(w);
    CHECK(t && strcmp(t, "from w2") == 0, "ownership handover content visible");
    free(t);
    CHECK(px_window_clipboard_is_owner(w2) == true, "w2 owns after its copy");
    CHECK(px_window_clipboard_is_owner(w) == false,  "w1 lost ownership");

    px_window_free(w2);
    px_window_free(w);

    printf("== clipboard: %s (%d failures) ==\n",
           failures ? "FAIL" : "ALL PASS", failures);
    return failures ? 1 : 0;
}
