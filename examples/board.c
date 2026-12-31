/*
 * board.c — the task board: a real application on the world kernel.
 *
 * This is not a tour of the kernel; it is a consumer of it — an
 * app whose ENTIRE state is the kernel's own session (no second
 * store anywhere), demonstrating the whole public face at work:
 *
 *   K1 the board's tasks are world objects (kernel-minted ids,
 *      world.create/world.act entries; erase is the built-in verb)
 *   K2 a drag is a TURN: pointer-down opens the gesture, the moves
 *      are buffered (the projection shows them MID-flight),
 *      pointer-up commits — a stale read (another actor moved the
 *      task first) refuses loudly; 'f' is the actor's override
 *   K3 the status bar is SETTLED: "left" and "progress" are
 *      derives; frame_end settles before it presents
 *   K4 the vocabulary owns the verbs: toggle is afforded iff the
 *      task is undone — the GATE checks it, not the app
 *   K5 the tasks PRESENT THEMSELVES: object nodes bound by id,
 *      the type's present fn fills them from the fields at the
 *      revision; the board's frame is the world plus two labels
 *   the audit runs inside every frame (world_frame_audit — the
 *      book's verification clause, live); 's'/'l' save and load
 *      the whole board through dump/restore (the round-trip:
 *      dump . restore = identity); 'u' undoes (the world rolls,
 *      the projection with it); 'c' compacts (the confirmed
 *      prefix folds; the epoch carries the world snapshot).
 *
 * Drivers (one handler, two feeds — the app's own law):
 *   - the built-in demo (no arguments): the scripted session below,
 *     fully deterministic — golden-pinned like every tour
 *   - a script file (board FILE): the same handler reading a
 *     caller's script; --interactive below for humans
 *   - interactive (BOARD_X11, built where X11 exists): the same
 *     handler fed by X11 events — click a task's checkbox column
 *     to toggle, drag its body to move, 'u' undo, 'f' force the
 *     refused gesture, 'c' compact, 's'/'l' save/load, 'p' write
 *     /tmp/board.bmp, 'q' quit
 *
 * Build: make build/board; make run-board runs the built-in demo.
 */
#include "planex/world.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ================= the vocabulary: a task ========================= */

static bool afford_toggle(void *ctx, world_obj_id id,
                          const char *fields)
{
    (void)ctx; (void)id;
    return strstr(fields, "\"done\":true") == NULL;  /* toggle is for
                                                      * the undone
                                                      * (K4: the gate
                                                      * enforces it) */
}
static const world_verb task_verbs[] = {
    {"toggle", afford_toggle},
    {"move",   NULL},          /* always afforded */
    {NULL, NULL},
};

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

/* K5: the type's form — the checkbox, the text, the rect at the
 * task's own (x,y). The kernel calls this at frame_end, after
 * settle, with the fields AT THE PRESENTED REVISION. */
static void present_task(void *ctx, world_obj_id id, const char *type,
                         const char *fields_json, world_node *into)
{
    char text[80], body[64];
    double x = json_num(fields_json, "x");
    double y = json_num(fields_json, "y");
    bool done = strstr(fields_json, "\"done\":true") != NULL;
    const char *hit = strstr(fields_json, "\"text\":\"");

    (void)ctx; (void)id; (void)type;
    snprintf(body, sizeof(body), "%s",
             hit ? hit + 8 : "");
    {
        char *end = strchr(body, '"');
        if (end) *end = '\0';
    }
    snprintf(text, sizeof(text), "%s%s",
             done ? "[x] " : "[ ] ", body);
    world_node_text(into, text);
    world_node_rect(into, x, y, 200, 20);
    world_node_flag(into, "bg", done ? "#2E5E4E" : "#F4F1EA");
}

static const world_type_def task_def = {"task", task_verbs,
                                        present_task, NULL};

/* ================= K3: the status bar's derives =================== */

static double d_left(void *ctx, world_read *r)
{
    world_obj_id ids[32];
    size_t n = world_read_each(r, ids, 32), i;
    double left = 0.0;
    (void)ctx;
    for (i = 0; i < n && i < 32; i++) {
        const char *f = world_read_fields(r, ids[i]);
        if (f && strstr(f, "\"done\":true") == NULL)
            left += 1.0;            /* extract NOW: the borrow ends at
                                      * the reader's NEXT call */
    }
    return left;
}
static double d_progress(void *ctx, world_read *r)
{
    world_obj_id ids[32];
    size_t n = world_read_each(r, ids, 32), i;
    double done = 0.0;
    (void)ctx;
    if (n == 0) return 0.0;
    for (i = 0; i < n && i < 32; i++) {
        const char *f = world_read_fields(r, ids[i]);
        if (f) done += (strstr(f, "\"done\":true") != NULL);
    }
    return 100.0 * done / (double)n;
}

/* ================= the app: one board, one session ================= */

typedef struct {
    world      *w;
    world_turn *drag;        /* the gesture in flight (K2) */
    char       *arch;        /* the stitched archive: every segment
                             * compaction handed out, in order
                             * (ADR-0103's recipe — save appends the
                             * dump's live tail to this) */
    size_t      arch_n;
} board;

static void board_render(board *b)
{
    world_node *root, *status;
    world_obj_id ids[32];
    size_t n = world_each(b->w, ids, 32), i;
    char text[64];

    world_settle(b->w);     /* the label reads SETTLED values
                             * (frame_end settles again — the law;
                             * this keeps the FIRST frame's label
                             * honest too) */
    root = world_frame_begin(b->w);
    for (i = 0; i < n; i++)
        (void)world_node_object(root, ids[i]);   /* K5: the tasks
                                                  * present
                                                  * themselves */
    snprintf(text, sizeof(text), "left = %.0f   progress = %.0f%%",
             world_derive_value(b->w, "left"),
             world_derive_value(b->w, "progress"));
    status = world_node_child(root, "label", "status");
    world_node_text(status, text);
    world_node_rect(status, 8, 220, 280, 16);
    (void)world_frame_end(b->w);                 /* frame_end settles
                                                  * first (the law) */
    printf("  frame: left=%.0f progress=%.0f%% audit=%zu\n",
           world_derive_value(b->w, "left"),
           world_derive_value(b->w, "progress"),
           world_frame_audit(b->w));             /* ADR-0118: the
                                                  * verification
                                                  * clause, live */
}

/* the drag gesture: pointer-down opens, moves buffer, pointer-up
 * commits — the whole K2 discipline in one app-level function */
static void board_drag_move(board *b, world_obj_id id, double x, double y)
{
    char fields[160];
    const char *f = world_fields(b->w, id);  /* the committed fields:
                                              * a buffered act
                                              * REPLACES the object's
                                              * fields — carry them
                                              * whole, or the drag
                                              * would clobber the
                                              * task */
    if (!f) return;
    snprintf(fields, sizeof(fields), "%s", f);
    {
        char *ax = strstr(fields, "\"x\":");
        if (ax) {
            char *ay = strstr(ax, "\"y\":");
            if (ay) {
                snprintf(ax, sizeof(fields) - (size_t)(ax - fields),
                         "\"x\":%.0f,\"y\":%.0f}", x, y);
                (void)ay;
            }
        }
    }
    if (!b->drag) {
        b->drag = world_turn_open(b->w, WORLD_HUMAN);
        (void)world_turn_read(b->drag, id);   /* the read-set: commit
                                               * must prove nobody
                                               * moved it first */
    }
    (void)world_turn_act(b->drag, id, "move", fields);
}
static int board_drag_end(board *b)
{
    int rc = world_turn_commit(b->drag);
    if (rc != 0)
        b->drag = NULL;    /* refused: the turn STAYS in CONFIRM —
                            * force or abort are the actor's next
                            * honest moves */
    return rc;
}
static void board_drag_abort(board *b)
{
    world_turn_abort(b->drag);
    b->drag = NULL;
}

static world_obj_id board_add(board *b, const char *text,
                              double x, double y)
{
    char fields[160];
    world_obj_id id;
    snprintf(fields, sizeof(fields),
             "{\"text\":\"%s\",\"done\":false,\"x\":%.0f,\"y\":%.0f}",
             text, x, y);
    id = world_create(b->w, "task", fields, WORLD_HUMAN);
    return id;   /* kernel-minted; 0 = the gate refused */
}

static void board_toggle(board *b, world_obj_id id)
{
    const char *f = world_fields(b->w, id);   /* the same scratch
                                                * discipline as the
                                                * dump: valid until
                                                * the next query */
    char fields[160], text[64];
    double x, y;
    bool done;
    const char *hit;

    if (!f) return;
    /* the app reads the fold and writes the whole fields back —
     * the kernel checks the affordance at the gate (K4), the app
     * only carries the state through */
    x = json_num(f, "x");
    y = json_num(f, "y");
    done = strstr(f, "\"done\":true") != NULL;
    hit = strstr(f, "\"text\":\"");
    if (!hit) return;
    snprintf(text, sizeof(text), "%s", hit + 8);
    {
        char *end = strchr(text, '"');
        if (end) *end = '\0';
    }
    snprintf(fields, sizeof(fields),
             "{\"text\":\"%s\",\"done\":%s,\"x\":%.0f,\"y\":%.0f}",
             text, done ? "false" : "true", x, y);
    if (world_act(b->w, id, "toggle", fields, WORLD_HUMAN) == 0)
        printf("  toggle refused (the gate: a done task affords no "
               "toggle)\n");
}

/* a fresh session's registrations (open and load share them) */
static void board_register(world *w)
{
    world_vocab_define(w, &task_def);
    (void)world_derive_new(w, "left", d_left, NULL);
    (void)world_derive_new(w, "progress", d_progress, NULL);
}

/* ================= the scripted driver =========================== */

/* the built-in demo session — the whole public face in twenty
 * lines: create, toggle, a drag that commits, a drag refused under
 * a machine act then FORCED, compaction, the stitched save/load
 * round trip, an undo, the dump */
static const char *const DEMO[] = {
    "add Buy milk",
    "add Ship the leg",
    "frame",
    "toggle 1",
    "frame",
    "drag 2 100 8",
    "drop",
    "frame",
    "drag 2 200 30",
    "machine 2",
    "drop",
    "force",
    "frame",
    "compact",
    "frame",
    "save /tmp/board.world",
    "load /tmp/board.world",
    "frame",
    "undo",
    "frame",
    "semantics",
    "dump",
    "quit",
    NULL,
};

static int board_script(board *b, FILE *in)
{
    char line[256];
    while (fgets(line, sizeof(line), in)) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        if (strncmp(line, "add ", 4) == 0) {
            static double row = 8;
            world_obj_id id = board_add(b, line + 4, 8, row);
            row += 22;
            printf("add: \"%s\" (id %lld, kernel-minted)\n", line + 4,
                   (long long)id);
        } else if (strncmp(line, "toggle ", 7) == 0) {
            board_toggle(b, (world_obj_id)atoll(line + 7));
        } else if (strncmp(line, "drag ", 5) == 0) {
            world_obj_id id = (world_obj_id)atoll(line + 5);
            char *rest = strchr(line + 5, ' ');
            double x = rest ? atof(rest + 1) : 0;
            char *rest2 = rest ? strchr(rest + 1, ' ') : NULL;
            double y = rest2 ? atof(rest2 + 1) : 0;
            board_drag_move(b, id, x, y);
            board_render(b);     /* the mid-gesture frame: K5 + K3
                                  * read the PROVISIONAL world */
        } else if (strcmp(line, "drop") == 0) {
            int rc = board_drag_end(b);
            printf("drop: commit=%d (0 = a stale read refused)\n", rc);
        } else if (strcmp(line, "abort") == 0) {
            board_drag_abort(b);
            printf("abort: the drag never happened\n");
        } else if (strncmp(line, "machine ", 8) == 0) {
            /* another actor moves a task under the open gesture —
             * the full fields carried (world.act REPLACES the
             * object's fields: dropping the rest would clobber
             * the task) */
            world_obj_id mid = (world_obj_id)atoll(line + 8);
            const char *f = world_fields(b->w, mid);
            if (f) {
                char fields[160], text[64];
                double x, y;
                bool done = strstr(f, "\"done\":true") != NULL;
                const char *hit = strstr(f, "\"text\":\"");
                x = json_num(f, "x");
                y = json_num(f, "y");
                snprintf(text, sizeof(text), "%s", hit ? hit + 8 : "");
                {
                    char *e = strchr(text, '"');
                    if (e) *e = '\0';
                }
                snprintf(fields, sizeof(fields),
                         "{\"text\":\"%s\",\"done\":%s,\"x\":250,\"y\":100}",
                         text, done ? "true" : "false");
                (void)x; (void)y;
                (void)world_act(b->w, mid, "move", fields,
                                WORLD_MACHINE);
                printf("machine: task %lld moved under the gesture\n",
                       (long long)mid);
            }
        } else if (strcmp(line, "force") == 0) {
            world_obj_id cf[8];
            size_t n = b->drag ? world_turn_conflicts(b->drag, cf, 8)
                               : 0;
            int rc = b->drag ? world_turn_force(b->drag) : -1;
            if (b->drag) b->drag = NULL;   /* the override spends it */
            printf("force: conflicts=%zu [%lld] commit=%d (the "
                   "actor's override)\n", n,
                   n ? (long long)cf[0] : -1LL, rc);
        } else if (strcmp(line, "frame") == 0) {
            board_render(b);
        } else if (strcmp(line, "undo") == 0) {
            (void)world_undo(b->w);
            printf("undo: the world rolls (the projection with it)\n");
        } else if (strcmp(line, "redo") == 0) {
            (void)world_redo(b->w);
            printf("redo\n");
        } else if (strncmp(line, "save ", 5) == 0) {
            FILE *out = fopen(line + 5, "w");
            if (out) {
                const char *d = world_dump(b->w);
                const char *tail = d;
                size_t lines = 0;
                const char *p;
                /* ADR-0103's recipe: a compacted session saves the
                 * STITCH — every handed-out segment in order, plus
                 * the dump's live tail after the epoch line (the
                 * dump itself is not restorable once folded) */
                if (world_floor(b->w) > 0) {
                    const char *nl = strchr(d, '\n');
                    tail = nl ? nl + 1 : d;
                }
                if (b->arch_n) fwrite(b->arch, 1, b->arch_n, out);
                fputs(tail, out);
                fclose(out);
                for (p = b->arch; p && *p; p++) if (*p == '\n') lines++;
                for (p = tail; *p; p++) if (*p == '\n') lines++;
                printf("save: %zu ledger lines — the whole board "
                       "(the stitched archive), one text file\n",
                       lines);
            }
        } else if (strncmp(line, "load ", 5) == 0) {
            FILE *fin = fopen(line + 5, "r");
            if (fin) {
                char *buf = (char *)malloc(65536);
                size_t got = fread(buf, 1, 65535, fin);
                fclose(fin);
                buf[got] = '\0';
                world *fresh = world_open("board");
                long n = world_restore(fresh, buf);
                printf("load: %ld entries restored "
                       "(dump . restore = identity)\n", n);
                world_close(b->w);
                b->w = fresh;
                board_register(b->w);
                free(buf);
            }
        } else if (strcmp(line, "compact") == 0) {
            char *seg = NULL;
            world_seq f = world_compact(b->w, 2, "{\"board\":\"v1\"}",
                                         &seg);
            printf("compact: floor=%lld (the confirmed prefix folded; "
                   "the mint and the epoch's world snapshot ride "
                   "along)\n", (long long)f);
            if (f > 0 && seg) {      /* the segment joins the stitch
                                      * (the archive's next save
                                      * replays it) */
                size_t sl = strlen(seg), al = b->arch_n;
                char *na = (char *)realloc(b->arch, al + sl + 1);
                if (na) {
                    if (al) memcpy(na + al, seg, sl + 1);
                    else   memcpy(na, seg, sl + 1);
                    b->arch = na;
                    b->arch_n = al + sl;
                }
            }
            free(seg);
        } else if (strcmp(line, "dump") == 0) {
            printf("--- the whole board, one history ---\n%s\n",
                   world_dump(b->w));
        } else if (strcmp(line, "semantics") == 0) {
            /* the semantics channel (ADR-0123): what a screen reader
             * would be told RIGHT NOW — rows, the change stream, and
             * the affordances of every object row */
            world_sem *sem = world_semantics(b->w);
            world_sem_change ch[64];
            size_t nch, i;
            if (!sem) { printf("semantics: no frame yet\n"); continue; }
            printf("--- semantics: %zu rows, the a11y channel ---\n",
                   world_sem_count(sem));
            printf("%s", world_sem_serialize(sem));
            nch = world_sem_changes(b->w, ch, 64);
            printf("--- the change stream (the readout in paths) ---\n");
            for (i = 0; i < nch && i < 64; i++) {
                static const char *const KN[] = { "added", "removed",
                                                  "changed" };
                printf("  %-8s %s\n",
                       KN[ch[i].kind] ? KN[ch[i].kind] : "?", ch[i].path);
            }
            printf("--- the affordances of the object rows ---\n");
            for (i = 0; i < world_sem_count(sem); i++) {
                const world_sem_node *r = world_sem_at(sem, i);
                const char *verbs[8];
                size_t nv;
                if (!r->object) continue;
                nv = world_sem_actions(b->w, r, verbs, 8);
                printf("  %s (%lld): ", r->path, (long long)r->object);
                { size_t k; for (k = 0; k < nv && k < 8; k++)
                    printf("%s%s", k ? " " : "", verbs[k]); }
                printf("\n");
            }
            world_sem_free(sem);
        } else if (strcmp(line, "quit") == 0) {
            break;
        } else if (line[0] == '\0') {
            continue;
        } else {
            printf("?? %s\n", line);
        }
    }
    return 0;
}

/* ================= the interactive driver (X11) ================== */

#ifdef BOARD_X11
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#define BW 300
#define BH 240

/* the blit, on the window tour's proven pattern: the raster is
 * 0x00RRGGBB, the visual's layout is whatever the server says —
 * convert per pixel, honestly */
static void blit(Display *dpy, Window win, world_raster *r,
                 uint32_t *fb)
{
    XImage *img;
    Visual *vis = DefaultVisual(dpy, DefaultScreen(dpy));
    int x, y, rsh, gsh, bsh;

    rsh = vis->red_mask > 0xFF0000 ? 16 : (vis->red_mask > 0xFF00 ? 8 : 0);
    gsh = vis->green_mask > 0xFF0000 ? 16 : (vis->green_mask > 0xFF00 ? 8 : 0);
    bsh = vis->blue_mask > 0xFF0000 ? 16 : (vis->blue_mask > 0xFF00 ? 8 : 0);
    for (y = 0; y < BH; y++)
        for (x = 0; x < BW; x++) {
            uint32_t p = world_raster_pixel(r, x, y);
            fb[y * BW + x] =
                (uint32_t)(((p >> 16) & 0xFF) << rsh) |
                (uint32_t)(((p >> 8) & 0xFF) << gsh) |
                (uint32_t)((p & 0xFF) << bsh);
        }
    img = XCreateImage(dpy, vis, 24, ZPixmap, 0, (char *)fb,
                       BW, BH, 32, 0);
    XPutImage(dpy, win, DefaultGC(dpy, DefaultScreen(dpy)), img,
              0, 0, 0, 0, BW, BH);
    XDestroyImage(img);
    XFlush(dpy);
}

static int board_x11(board *b)
{
    Display *dpy = XOpenDisplay(NULL);
    Window win;
    world_raster *r;
    uint32_t *fb;
    XEvent ev;
    int screen, running = 1;

    if (!dpy) {
        fprintf(stderr, "board: no display\n");
        return 1;
    }
    screen = DefaultScreen(dpy);
    win = XCreateSimpleWindow(dpy, RootWindow(dpy, screen),
                              0, 0, BW, BH, 0,
                              BlackPixel(dpy, screen),
                              WhitePixel(dpy, screen));
    XStoreName(dpy, win, "the world board");
    XSelectInput(dpy, win, ExposureMask | ButtonPressMask |
                       ButtonReleaseMask | KeyPressMask);
    XMapWindow(dpy, win);
    r = world_raster_new(BW, BH);
    fb = (uint32_t *)malloc((size_t)BW * BH * sizeof(uint32_t));

    while (running) {
        XNextEvent(dpy, &ev);
        if (ev.type == Expose) {
            world_raster_render(b->w, r);
            blit(dpy, win, r, fb);
        } else if (ev.type == ButtonPress) {
            double px = ev.xbutton.x, py = ev.xbutton.y;
            world_obj_id hit = 0;
            world_obj_id ids[32];
            size_t n = world_each(b->w, ids, 32), i;
            for (i = 0; i < n; i++) {
                const char *f = world_fields(b->w, ids[i]);
                if (!f) continue;
                double x = json_num(f, "x"), y = json_num(f, "y");
                if (px >= x && px < x + 200 && py >= y && py < y + 20)
                    hit = ids[i];
            }
            if (hit) {
                /* the checkbox column toggles; the body drags */
                if (px < 24) board_toggle(b, hit);
                else board_drag_move(b, hit, px - 10, py - 10);
            }
        } else if (ev.type == ButtonRelease) {
            if (b->drag) {
                if (board_drag_end(b) == 0)
                    printf("(stale read refused — 'f' to force)\n");
            }
            world_raster_render(b->w, r);
            blit(dpy, win, r, fb);
        } else if (ev.type == KeyPress) {
            char key = '\0';
            XLookupString(&ev.xkey, &key, 1, NULL, NULL);
            if (key == 'q') running = 0;
            else if (key == 'u') (void)world_undo(b->w);
            else if (key == 'f') {
                if (b->drag) {
                    (void)world_turn_force(b->drag);
                    b->drag = NULL;
                }
            }
            else if (key == 'c')
                (void)world_compact(b->w, 2, NULL, NULL);
            else if (key == 's') {
                FILE *out = fopen("board.world", "w");
                if (out) { fputs(world_dump(b->w), out); fclose(out); }
            } else if (key == 'p') {
                world_raster_render(b->w, r);
                (void)world_raster_write_bmp(r, "/tmp/board.bmp");
            } else if (key == 'l') {
                FILE *fin = fopen("board.world", "r");
                if (fin) {
                    char *buf = (char *)malloc(65536);
                    size_t got = fread(buf, 1, 65535, fin);
                    fclose(fin);
                    buf[got] = '\0';
                    {
                        world *fresh = world_open("board");
                        (void)world_restore(fresh, buf);
                        world_close(b->w);
                        b->w = fresh;
                        board_register(b->w);
                    }
                    free(buf);
                }
            }
        }
    }
    free(fb);
    world_raster_free(r);
    XCloseDisplay(dpy);
    return 0;
}
#endif /* BOARD_X11 */

/* ================================================================== */

int main(int argc, char **argv)
{
    board b;
    b.w = world_open("board");
    b.drag = NULL;
    b.arch = NULL;
    b.arch_n = 0;
    board_register(b.w);

#ifdef BOARD_X11
    if (argc > 1 && strcmp(argv[1], "--interactive") == 0)
        return board_x11(&b);
#else
    (void)argv;
#endif
    printf("== the task board: a real application on the world kernel ==\n");
    if (argc > 1) {                   /* a caller's script file */
        FILE *in = fopen(argv[1], "r");
        if (in) {
            board_script(&b, in);
            fclose(in);
        } else {
            printf("?? cannot open %s\n", argv[1]);
        }
    } else {                          /* the built-in demo */
        FILE *demo = tmpfile();
        int i;
        if (demo) {
            for (i = 0; DEMO[i]; i++) {
                fputs(DEMO[i], demo);
                fputc('\n', demo);
            }
            rewind(demo);
            board_script(&b, demo);
            fclose(demo);
        }
    }
    world_close(b.w);
    free(b.arch);
    return 0;
}
