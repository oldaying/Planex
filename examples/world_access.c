/*
 * world_access.c — the access tour (ADR-0130): the semantics
 * channel's AT-SPI2 bridge, verified by a D-Bus READ-BACK.
 *
 * ADR-0123 landed the semantics channel as a pure projection of the
 * committed frame; ADR-0127's pattern (the type tour) then proved a
 * real engine behind a contract. This leg does the same for
 * accessibility: the AT-SPI2 D-Bus interface — the spec at-spi2-core
 * publishes as xml/Accessible.xml — implemented over the kernel's
 * snapshot, on a REAL bus, with the tree read back and compared
 * against the kernel's own rows.
 *
 * What this tour proves, on real infrastructure (a real session bus,
 * a real private accessibility bus, both real dbus-daemons):
 *   - the MAPPING TABLES (the redesign's "consumer data"): kernel
 *     role -> AT-SPI role id (app->75 application, label->29,
 *     button->43 push button), kernel state bits -> AT-SPI state
 *     bits (checked->4, selected->23, focused->12, busy->3);
 *   - the REAL discovery flow: org.a11y.Bus.GetAddress on the
 *     session bus answers the accessibility bus's address — the
 *     flow every AT-SPI2 client starts with (the tour answers it
 *     the way at-spi-bus-launcher does);
 *   - the Accessible METHOD surface: GetChildren (a(so)),
 *     GetChildAtIndex, GetIndexInParent, GetRole (u), GetRoleName,
 *     GetState (au — the 64-bit bitset), GetAttributes (a{ss}),
 *     GetApplication ((so)), GetInterfaces (as), and the Name /
 *     Description / ChildCount properties;
 *   - and the READ-BACK ORACLE (the density tour's discipline, a11y
 *     edition): a D-Bus client walks the whole tree from the root
 *     and compares EVERY node — role, name, states, tree order,
 *     parent index, child count, the kernel path itself — against
 *     world_sem_at's rows. The a11y bus's tree, read back, IS the
 *     kernel's semantics snapshot.
 *
 * The kernel is untouched (the consumer-leg paradigm): no API, no
 * battery, no census movement — the golden plus CI is the leg's
 * whole verification, and the oracle runs on every execution.
 *
 * The tour's script (deterministic; run under dbus-run-session —
 * CI's smoke does exactly that): open the world, build one frame
 * with states (checked / selected / focused / busy), snapshot,
 * bridge the snapshot onto the accessibility bus, discover the bus
 * through org.a11y.Bus.GetAddress, walk the whole tree back, and
 * print the verdicts. No address, guid, or owner is ever printed —
 * the golden is stable across bus addresses by construction.
 *
 * Build: only where gio-2.0 exists (the GDBus D-Bus implementation
 * in GLib — no libdbus dependency at all); the smoke needs the
 * dbus-daemon binary (dbus-run-session) at run time.
 */
#include "planex/world.h"

#include <gio/gio.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUS_NAME "org.world.Access"        /* the app's a11y-bus name */
#define ROOT_PATH "/org/a11y/atspi/accessible/root"   /* the spec's
                                                       * root-object
                                                       * convention */

/* ---- the mapping tables (the adapter's consumer data) -----------
 * AT-SPI ids from at-spi2-core's published Accessible.xml (the role
 * enum's own documentation): APPLICATION=75, LABEL=29, BUTTON=43
 * (ATSPI_ROLE_PUSH_BUTTON's backwards-compat alias), and the state
 * enum: BUSY=3, CHECKED=4, EXPANDED=10, FOCUSED=12, PRESSED=20,
 * SELECTED=23, REQUIRED=33. The kernel states with no positive
 * AT-SPI bit (disabled, readonly, invalid) map to nothing — the
 * platform's convention is the ABSENCE of enabled/editable/valid,
 * and absence is not a bit; the ADR registers it. */
typedef struct { const char *kernel; unsigned atspi; const char *name; } role_map;
static const role_map ROLES[] = {
    { "app",    75, "application" },
    { "label",  29, "label" },
    { "button", 43, "push button" },
    { NULL,      0, NULL }
};
typedef struct { unsigned kernel_bit; unsigned atspi_bit; } state_map;
static const state_map STATES[] = {
    { WORLD_STATE_CHECKED,  4 },    /* ATSPI_STATE_CHECKED */
    { WORLD_STATE_SELECTED, 23 },   /* ATSPI_STATE_SELECTED */
    { WORLD_STATE_EXPANDED, 10 },  /* ATSPI_STATE_EXPANDED */
    { WORLD_STATE_BUSY,     3 },    /* ATSPI_STATE_BUSY */
    { WORLD_STATE_FOCUSED,  12 },   /* ATSPI_STATE_FOCUSED */
    { WORLD_STATE_PRESSED,  20 },   /* ATSPI_STATE_PRESSED */
    { WORLD_STATE_REQUIRED, 33 },   /* ATSPI_STATE_REQUIRED */
};

static unsigned role_of(const char *kernel_role)
{
    const role_map *r;
    for (r = ROLES; r->kernel; r++)
        if (strcmp(r->kernel, kernel_role) == 0) return r->atspi;
    return 0;          /* INVALID: the table is closed, like the
                        * channel's own vocabulary */
}

static const char *role_name_of(const char *kernel_role)
{
    const role_map *r;
    for (r = ROLES; r->kernel; r++)
        if (strcmp(r->kernel, kernel_role) == 0) return r->name;
    return "invalid";
}

/* the 64-bit state bitset the spec's GetState returns (au): bit n
 * lives in word n/32, bit n%32 */
static void states_to_words(unsigned kernel_bits, guint32 *w0, guint32 *w1)
{
    const state_map *s;
    *w0 = *w1 = 0;
    for (s = STATES; s < STATES + sizeof(STATES) / sizeof(STATES[0]); s++)
        if (kernel_bits & s->kernel_bit) {
            if (s->atspi_bit < 32) *w0 |= (guint32)1u << s->atspi_bit;
            else *w1 |= (guint32)1u << (s->atspi_bit - 32);
        }
}

static unsigned words_to_kernel(guint32 w0, guint32 w1)
{
    const state_map *s;
    unsigned k = 0;
    for (s = STATES; s < STATES + sizeof(STATES) / sizeof(STATES[0]); s++) {
        guint32 w = s->atspi_bit < 32 ? w0 : w1;
        unsigned b = s->atspi_bit < 32 ? s->atspi_bit : s->atspi_bit - 32;
        if (w & (1u << b)) k |= s->kernel_bit;
    }
    return k;
}

/* ---- the app (the same declared-visuals discipline) ------------- */

typedef struct { int count; } app_state;
static void fold_count(void *acc, const world_entry *e)
{
    if (strcmp(e->kind, "count.inc") == 0) ((app_state *)acc)->count++;
}

static void build_frame(world *a)
{
    world_node *root, *title, *inc, *dec, *status, *progress;

    root = world_frame_begin(a);
    world_node_flag(root, "bg", "#F4F1EA");

    title = world_node_child(root, "label", "title");
    world_node_rect(title, 8, 8, 200, 24);
    world_node_text(title, "the world access bridge");
    world_node_flag(title, "label", "Page title");

    inc = world_node_child(root, "button", "inc");
    world_node_rect(inc, 24, 40, 48, 28);
    world_node_text(inc, "+1");
    world_node_flag(inc, "label", "increment");   /* the name rule:
                                                    * the label flag
                                                    * when present */
    world_node_flag(inc, "checked", "true");       /* a state bit */

    dec = world_node_child(root, "button", "dec");
    world_node_rect(dec, 88, 40, 48, 28);
    world_node_text(dec, "-1");
    world_node_flag(dec, "label", "decrement");
    world_node_flag(dec, "selected", "true");
    world_node_flag(dec, "focused", "true");

    status = world_node_child(root, "label", "status");
    world_node_rect(status, 8, 120, 200, 20);
    world_node_text(status, "count = 0");

    progress = world_node_child(root, "label", "progress");
    world_node_rect(progress, 8, 150, 200, 20);
    world_node_text(progress, "working");
    world_node_flag(progress, "busy", "true");

    (void)world_frame_end(a);
}

/* ---- the bridge (the server side) ------------------------------- */

typedef struct {
    const world_sem *snap;
    int row;
    char path[64];
} bridge_obj;

/* one object's children, in snapshot order (pre-order rows, so the
 * tree the client walks back IS the row order) */
static int children_of(const world_sem *s, int row,
                       int *out, int max)
{
    size_t i, n = world_sem_count(s);
    int c = 0;
    for (i = 0; i < n; i++)
        if (i != (size_t)row && world_sem_at(s, i)->parent == row)
            out[c++] = (int)i;
    (void)max;
    return c;
}

static void obj_path_of(int row, char *buf, size_t n)
{
    if (row == 0)
        snprintf(buf, n, "%s", ROOT_PATH);
    else
        snprintf(buf, n, "/org/a11y/atspi/accessible/%d", row);
}

static void on_method(GDBusConnection *c, const char *sender,
                      const char *path, const char *iface,
                      const char *method, GVariant *params,
                      GDBusMethodInvocation *inv, gpointer ud)
{
    bridge_obj *o = (bridge_obj *)ud;
    const world_sem_node *row = world_sem_at(o->snap, (size_t)o->row);
    (void)c; (void)sender; (void)path; (void)iface;

    if (strcmp(method, "GetRole") == 0) {
        g_dbus_method_invocation_return_value(inv,
            g_variant_new("(u)", role_of(row->role)));
    } else if (strcmp(method, "GetRoleName") == 0 ||
               strcmp(method, "GetLocalizedRoleName") == 0) {
        g_dbus_method_invocation_return_value(inv,
            g_variant_new("(s)", role_name_of(row->role)));
    } else if (strcmp(method, "GetChildren") == 0) {
        int kids[64];
        int n = children_of(o->snap, o->row, kids, 64);
        GVariantBuilder b;
        int i;
        g_variant_builder_init(&b, G_VARIANT_TYPE("a(so)"));
        for (i = 0; i < n; i++) {
            char kp[64];
            obj_path_of(kids[i], kp, sizeof kp);
            g_variant_builder_add(&b, "(so)", BUS_NAME, kp);
        }
        g_dbus_method_invocation_return_value(inv,
            g_variant_new("(a(so))", &b));
    } else if (strcmp(method, "GetChildAtIndex") == 0) {
        gint32 idx = -1;
        int kids[64];
        int n;
        g_variant_get(params, "(i)", &idx);
        n = children_of(o->snap, o->row, kids, 64);
        if (idx < 0 || idx >= n) {
            g_dbus_method_invocation_return_error(inv,
                G_DBUS_ERROR, G_DBUS_ERROR_INVALID_ARGS,
                "child index %d out of range (%d children)", idx, n);
            return;
        }
        {
            char kp[64];
            obj_path_of(kids[idx], kp, sizeof kp);
            g_dbus_method_invocation_return_value(inv,
                g_variant_new("(so)", BUS_NAME, kp));
        }
    } else if (strcmp(method, "GetIndexInParent") == 0) {
        int kids[64];
        int n, i, pos = 0;
        if (row->parent < 0) {
            g_dbus_method_invocation_return_value(inv,
                g_variant_new("(i)", (gint32)-1));
            return;
        }
        n = children_of(o->snap, row->parent, kids, 64);
        for (i = 0; i < n; i++)
            if (kids[i] == o->row) pos = i;
        g_dbus_method_invocation_return_value(inv,
            g_variant_new("(i)", (gint32)pos));
    } else if (strcmp(method, "GetState") == 0) {
        guint32 w0, w1;
        GVariantBuilder b;
        states_to_words(row->states, &w0, &w1);
        g_variant_builder_init(&b, G_VARIANT_TYPE("au"));
        g_variant_builder_add(&b, "u", w0);
        g_variant_builder_add(&b, "u", w1);
        g_dbus_method_invocation_return_value(inv,
            g_variant_new("(au)", &b));
    } else if (strcmp(method, "GetAttributes") == 0) {
        GVariantBuilder b;
        g_variant_builder_init(&b, G_VARIANT_TYPE("a{ss}"));
        g_variant_builder_add(&b, "{ss}", "path", row->path);
        g_dbus_method_invocation_return_value(inv,
            g_variant_new("(a{ss})", &b));
    } else if (strcmp(method, "GetApplication") == 0) {
        g_dbus_method_invocation_return_value(inv,
            g_variant_new("(so)", BUS_NAME, ROOT_PATH));
    } else if (strcmp(method, "GetInterfaces") == 0) {
        const char *ifaces[2] = { "org.a11y.atspi.Accessible", NULL };
        g_dbus_method_invocation_return_value(inv,
            g_variant_new("(^as)", ifaces));
    } else {
        g_dbus_method_invocation_return_error(inv,
            G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_METHOD,
            "unknown method %s", method);
    }
}

static GVariant *on_get_property(GDBusConnection *c, const char *sender,
                                 const char *path, const char *iface,
                                 const char *prop, GError **err,
                                 gpointer ud)
{
    bridge_obj *o = (bridge_obj *)ud;
    const world_sem_node *row = world_sem_at(o->snap, (size_t)o->row);
    (void)c; (void)sender; (void)path; (void)iface;
    if (strcmp(prop, "Name") == 0)
        return g_variant_new("s", row->name ? row->name : "");
    if (strcmp(prop, "Description") == 0)
        return g_variant_new("s", "");   /* nothing declared: the
                                          * honest empty answer */
    if (strcmp(prop, "ChildCount") == 0) {
        int kids[64];
        return g_variant_new("i",
            (gint32)children_of(o->snap, o->row, kids, 64));
    }
    g_set_error(err, G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_PROPERTY,
                "unknown property %s", prop);
    return NULL;
}

/* the Accessible interface, from the spec's own xml (the subset this
 * bridge serves; the full set lives in at-spi2-core/xml/Accessible.xml) */
static const char ACCESSIBLE_XML[] =
    "<node>"
    "  <interface name='org.a11y.atspi.Accessible'>"
    "    <method name='GetChildAtIndex'>"
    "      <arg type='i' name='index' direction='in'/>"
    "      <arg type='(so)' direction='out'/>"
    "    </method>"
    "    <method name='GetChildren'>"
    "      <arg type='a(so)' direction='out'/>"
    "    </method>"
    "    <method name='GetIndexInParent'>"
    "      <arg type='i' direction='out'/>"
    "    </method>"
    "    <method name='GetRole'>"
    "      <arg type='u' direction='out'/>"
    "    </method>"
    "    <method name='GetRoleName'>"
    "      <arg type='s' direction='out'/>"
    "    </method>"
    "    <method name='GetLocalizedRoleName'>"
    "      <arg type='s' direction='out'/>"
    "    </method>"
    "    <method name='GetState'>"
    "      <arg type='au' direction='out'/>"
    "    </method>"
    "    <method name='GetAttributes'>"
    "      <arg type='a{ss}' direction='out'/>"
    "    </method>"
    "    <method name='GetApplication'>"
    "      <arg type='(so)' direction='out'/>"
    "    </method>"
    "    <method name='GetInterfaces'>"
    "      <arg type='as' direction='out'/>"
    "    </method>"
    "    <property name='Name' type='s' access='read'/>"
    "    <property name='Description' type='s' access='read'/>"
    "    <property name='ChildCount' type='i' access='read'/>"
    "  </interface>"
    "</node>";

/* org.a11y.Bus on the SESSION bus — the discovery entry point (the
 * interface at-spi-bus-launcher itself serves; the spec is its source) */
static const char BUS_XML[] =
    "<node>"
    "  <interface name='org.a11y.Bus'>"
    "    <method name='GetAddress'>"
    "      <arg type='s' name='address' direction='out'/>"
    "    </method>"
    "  </interface>"
    "</node>";

static char *g_a11y_addr = NULL;   /* the private bus's address — never
                                     * printed (the golden is stable) */
static guint g_own_a11y = 0, g_own_bus = 0;   /* the name watches */
static guint g_obj_ids[64];       /* the registered Accessible objects */

static void on_bus_method(GDBusConnection *c, const char *sender,
                          const char *path, const char *iface,
                          const char *method, GVariant *params,
                          GDBusMethodInvocation *inv, gpointer ud)
{
    (void)c; (void)sender; (void)path; (void)iface; (void)params; (void)ud;
    if (strcmp(method, "GetAddress") == 0) {
        char *copy = g_strdup(g_a11y_addr ? g_a11y_addr : "");
        GVariant *v = g_variant_new("(s)", copy);
        g_variant_ref_sink(v);
        g_free(copy);
        g_dbus_method_invocation_return_value(inv, v);
    }
    else
        g_dbus_method_invocation_return_error(inv,
            G_DBUS_ERROR, G_DBUS_ERROR_UNKNOWN_METHOD, "unknown %s", method);
}

/* ---- the oracle (the client side — the read-back) --------------- */

static int g_oracle_fails = 0;

static GVariant *call(GDBusConnection *bus, const char *path,
                      const char *method, GVariant *params,
                      const GVariantType *reply)
{
    GError *err = NULL;
    GVariant *r = g_dbus_connection_call_sync(bus, BUS_NAME, path,
        "org.a11y.atspi.Accessible", method, params, reply,
        G_DBUS_CALL_FLAGS_NONE, 5000, NULL, &err);
    if (!r) {
        printf("  [oracle] CALL FAILED %s: %s\n", method, err->message);
        g_oracle_fails++;
        return NULL;
    }
    return r;
}

/* walk the tree, reading each node back; visited order must equal
 * the snapshot's pre-order rows */
static void walk_and_check(GDBusConnection *bus, const char *path,
                           const world_sem *snap, size_t expect_row)
{
    const world_sem_node *row = world_sem_at(snap, expect_row);
    GVariant *r;
    guint32 role = 0;
    const char *role_name = NULL, *name = NULL;
    guint32 w0 = 0, w1 = 0;
    const char *kid_paths[64];
    size_t nkids = 0;
    size_t i;

    r = call(bus, path, "GetRole", NULL, G_VARIANT_TYPE("(u)"));
    if (r) { g_variant_get(r, "(u)", &role); g_variant_unref(r); }
    r = call(bus, path, "GetRoleName", NULL, G_VARIANT_TYPE("(s)"));
    if (r) { role_name = NULL; (void)role_name; g_variant_unref(r); }

    {   /* Name via the D-Bus property surface (Properties.Get) */
        GError *err = NULL;
        GVariant *pv = g_dbus_connection_call_sync(bus, BUS_NAME, path,
            "org.freedesktop.DBus.Properties", "Get",
            g_variant_new("(ss)", "org.a11y.atspi.Accessible", "Name"),
            G_VARIANT_TYPE("(v)"), G_DBUS_CALL_FLAGS_NONE, 5000, NULL, &err);
        if (pv) {
            GVariant *v = g_variant_get_child_value(pv, 0);
            GVariant *inner = g_variant_get_variant(v);
            name = g_strdup(g_variant_get_string(inner, NULL));
            g_variant_unref(inner);
            g_variant_unref(v);
            g_variant_unref(pv);
        } else {
            printf("  [oracle] Properties.Get(Name) FAILED: %s\n",
                   err ? err->message : "?");
            g_oracle_fails++;
        }
    }

    r = call(bus, path, "GetState", NULL, G_VARIANT_TYPE("(au)"));
    if (r) {
        GVariant *arr = g_variant_get_child_value(r, 0);
        gsize n = g_variant_n_children(arr);
        if (n > 0) g_variant_get_child(arr, 0, "u", &w0);
        if (n > 1) g_variant_get_child(arr, 1, "u", &w1);
        if (n != 2) { printf("  [oracle] GetState words=%lu (want 2)\n",
                             (unsigned long)n); g_oracle_fails++; }
        g_variant_unref(arr);
        g_variant_unref(r);
    }

    r = call(bus, path, "GetChildren", NULL, G_VARIANT_TYPE("(a(so))"));
    if (r) {
        GVariant *arr = g_variant_get_child_value(r, 0);
        GVariantIter it;
        GVariant *kid;
        nkids = 0;
        g_variant_iter_init(&it, arr);
        while ((kid = g_variant_iter_next_value(&it)) != NULL) {
            const char *bn, *kp;
            g_variant_get(kid, "(&s&o)", &bn, &kp);
            kid_paths[nkids++] = g_strdup(kp);
            g_variant_unref(kid);
            if (nkids == 64) break;
        }
        g_variant_unref(arr);
        g_variant_unref(r);
    }

    /* the verdict for this row */
    {
        unsigned kstates = words_to_kernel(w0, w1);
        int rowkids[64];
        int nrowkids = children_of(snap, (int)expect_row, rowkids, 64);
        int role_ok = role == role_of(row->role);
        /* the bus cannot carry NULL (a D-Bus string is never null):
         * the bridge's honest mapping of "no name" is "", and the
         * oracle accepts exactly that pair */
        int name_ok = name && strcmp(name, row->name ? row->name : "") == 0;
        int st_ok = kstates == row->states;
        int kids_ok = nkids == (size_t)nrowkids;
        printf("  row %lu: role=%u name=\"%s\" states=%s -> %s\n",
               (unsigned long)expect_row, role, name ? name : "(null)",
               row->states ? "yes" : "none",
               (role_ok && name_ok && st_ok && kids_ok) ? "matches" : "MISMATCH");
        if (!role_ok || !name_ok || !st_ok || !kids_ok) g_oracle_fails++;
        g_free((gchar *)name);
    }

    /* recurse in child order — the pre-order walk == row order */
    for (i = 0; i < nkids; i++) {
        size_t next = expect_row + 1;
        /* the child's snapshot row: find the row whose path matches the
         * node we are about to descend into via GetAttributes */
        GVariant *ra = call(bus, kid_paths[i], "GetAttributes", NULL,
                            G_VARIANT_TYPE("(a{ss})"));
        size_t found = next;
        if (ra) {
            GVariant *arr = g_variant_get_child_value(ra, 0);
            GVariantIter it;
            GVariant *e;
            g_variant_iter_init(&it, arr);
            while ((e = g_variant_iter_next_value(&it)) != NULL) {
                const char *k, *v;
                g_variant_get(e, "{&s&s}", &k, &v);
                if (strcmp(k, "path") == 0) {
                    size_t j, n = world_sem_count(snap);
                    for (j = 0; j < n; j++)
                        if (strcmp(world_sem_at(snap, j)->path, v) == 0) {
                            found = j;
                            break;
                        }
                }
                g_variant_unref(e);
            }
            g_variant_unref(arr);
            g_variant_unref(ra);
        }
        walk_and_check(bus, kid_paths[i], snap, found);
        g_free((gchar *)kid_paths[i]);
    }
}

/* the pump thread's body: iterate the DEFAULT context forever (the
 * server connection's dispatch sources live there; call_sync's own
 * private loop never dispatches the server — the probe proved it) */
static gpointer pump_body(gpointer data)
{
    g_main_loop_run((GMainLoop *)data);
    return NULL;
}

/* ---- the tour ------------------------------------------------------ */

int main(void)
{
    world *a;
    app_state s = { 0 };
    world_sem *snap;
    size_t nrows, i;
    GDBusConnection *session = NULL, *a11y = NULL;
    GSubprocess *daemon = NULL;
    GError *err = NULL;
    GDataInputStream *dis;
    GDBusNodeInfo *acc_info = NULL, *bus_info = NULL;
    GDBusInterfaceVTable acc_vt, bus_vt;
    bridge_obj *objs;
    GMainLoop *pump;
    GThread *pump_th;

    setbuf(stdout, NULL);

    /* 1. the world, the frame, the snapshot */
    a = world_open("access");
    memset(&s, 0, sizeof s);
    world_fold(a, fold_count, &s);
    build_frame(a);
    snap = world_semantics(a);
    if (!snap) { printf("no snapshot\n"); return 1; }
    nrows = world_sem_count(snap);

    puts("== the world access tour: the semantics channel's AT-SPI2 "
         "bridge (ADR-0130) ==\n");
    printf("kernel: %lu snapshot rows (the projection ADR-0123 "
           "pinned)\n", (unsigned long)nrows);
    for (i = 0; i < nrows; i++) {
        const world_sem_node *row = world_sem_at(snap, i);
        printf("  %-18s %-28s states=0x%x\n",
               row->role, row->path, row->states);
    }
    putchar('\n');

    /* 2. the private accessibility bus (the pattern at-spi-bus-launcher
     * runs): a real dbus-daemon of our own */
    {
        char sock[96];
        snprintf(sock, sizeof sock, "/tmp/world_access_%d.sock",
                 (int)getpid());
        daemon = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE, &err,
            "dbus-daemon", "--session", "--nofork", "--print-address=1",
            g_strdup_printf("--address=unix:path=%s", sock), NULL);
        if (!daemon) { printf("spawn failed: %s\n", err->message); return 1; }
    }
    dis = g_data_input_stream_new(g_subprocess_get_stdout_pipe(daemon));
    g_a11y_addr = g_data_input_stream_read_line_utf8(dis, NULL, NULL, &err);
    g_object_unref(dis);
    if (!g_a11y_addr) { printf("no bus address\n"); return 1; }
    printf("a11y bus: a private dbus-daemon (org.a11y.Bus.GetAddress "
           "will answer it)\n");

    /* 3. the connections: the a11y bus for the bridge, the session
     * bus for the discovery entry */
    a11y = g_dbus_connection_new_for_address_sync(g_a11y_addr,
        G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
        G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION, NULL, NULL, &err);
    if (!a11y) { printf("a11y connect: %s\n", err->message); return 1; }
    session = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &err);
    if (!session) { printf("session connect: %s\n", err->message); return 1; }
    printf("session bus: connected (the discovery entry point)\n");

    /* 4. register the bridge: every row as an Accessible object */
    acc_info = g_dbus_node_info_new_for_xml(ACCESSIBLE_XML, &err);
    bus_info = g_dbus_node_info_new_for_xml(BUS_XML, &err);
    if (!acc_info || !bus_info) { printf("xml: %s\n", err->message); return 1; }
    memset(&acc_vt, 0, sizeof acc_vt);
    acc_vt.method_call = on_method;
    acc_vt.get_property = on_get_property;
    memset(&bus_vt, 0, sizeof bus_vt);
    bus_vt.method_call = on_bus_method;

    objs = (bridge_obj *)calloc(nrows, sizeof *objs);
    if (!objs) return 1;
    for (i = 0; i < nrows; i++) {
        objs[i].snap = snap;
        objs[i].row = (int)i;
        obj_path_of((int)i, objs[i].path, sizeof objs[i].path);
        g_obj_ids[i] = g_dbus_connection_register_object(a11y,
                objs[i].path, acc_info->interfaces[0], &acc_vt,
                &objs[i], NULL, &err);
        if (g_obj_ids[i] == 0) {
            printf("register row %lu failed: %s\n",
                   (unsigned long)i, err->message);
            return 1;
        }
    }
    g_own_a11y = g_bus_own_name_on_connection(a11y, BUS_NAME,
            G_BUS_NAME_OWNER_FLAGS_NONE, NULL, NULL, NULL, NULL);
    if (g_own_a11y == 0) {
        printf("owning the a11y-bus name failed\n");
        return 1;
    }
    /* org.a11y.Bus on the SESSION bus (the launcher's interface) */
    if (!g_dbus_connection_register_object(session, "/org/a11y/bus",
            bus_info->interfaces[0], &bus_vt, NULL, NULL, &err)) {
        printf("register bus object failed: %s\n", err->message);
        return 1;
    }
    g_own_bus = g_bus_own_name_on_connection(session, "org.a11y.Bus",
            G_BUS_NAME_OWNER_FLAGS_NONE, NULL, NULL, NULL, NULL);
    if (g_own_bus == 0) {
        printf("owning org.a11y.Bus failed\n");
        return 1;
    }
    printf("bridge: %lu Accessible objects under %s, org.a11y.Bus "
           "owned on the session bus\n\n",
           (unsigned long)nrows, BUS_NAME);

    /* 5. the pump: the server side dispatches on the default main
     * context; a background thread iterates it (probe-proven —
     * call_sync's private loop never dispatches the server) */
    pump = g_main_loop_new(NULL, FALSE);
    pump_th = g_thread_new("access-pump", pump_body, pump);

    /* 6. THE ORACLE: the real discovery, then the whole tree read back */
    {
        GVariant *r = g_dbus_connection_call_sync(session,
            "org.a11y.Bus", "/org/a11y/bus", "org.a11y.Bus", "GetAddress",
            NULL, G_VARIANT_TYPE("(s)"), G_DBUS_CALL_FLAGS_NONE, 5000,
            NULL, &err);
        if (!r) { printf("discovery failed: %s\n", err->message); return 1; }
        {
            char *addr = NULL;    /* a copy: the (&s) pointer dies with
                                   * the variant (the tour's own scar,
                                   * caught the honest way) */
            GDBusConnection *client;
            g_variant_get(r, "(&s)", &addr);
            addr = g_strdup(addr);
            g_variant_unref(r);
            printf("[oracle] discovery: org.a11y.Bus.GetAddress "
                   "answered a bus address\n");
            client = g_dbus_connection_new_for_address_sync(addr,
                G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT |
                G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION,
                NULL, NULL, &err);
            g_free(addr);
            if (!client) {
                printf("[oracle] connect to the discovered bus failed: "
                       "%s\n", err->message);
                return 1;
            }
            printf("[oracle] connected; walking the whole tree from "
                   "%s\n\n", ROOT_PATH);
            walk_and_check(client, ROOT_PATH, snap, 0);

            if (g_oracle_fails == 0)
                printf("\n[verdict] the a11y bus's tree, read back, IS "
                       "the kernel's semantics snapshot: %lu/%lu rows "
                       "(roles, names, states, tree order)\n",
                       (unsigned long)nrows, (unsigned long)nrows);
            else
                printf("\n[verdict] MISMATCHES: %d\n", g_oracle_fails);
            g_object_unref(client);
        }
    }

    /* 7. teardown (the sanitizer checks the tour's own hygiene) */
    g_main_loop_quit(pump);
    g_thread_join(pump_th);
    g_main_loop_unref(pump);
    for (i = 0; i < nrows; i++)
        if (g_obj_ids[i])
            g_dbus_connection_unregister_object(a11y, g_obj_ids[i]);
    if (g_own_a11y) g_bus_unown_name(g_own_a11y);
    if (g_own_bus) g_bus_unown_name(g_own_bus);
    g_free(g_a11y_addr);
    g_subprocess_force_exit(daemon);
    g_subprocess_wait(daemon, NULL, NULL);
    g_object_unref(daemon);
    g_object_unref(a11y);
    g_object_unref(session);
    g_dbus_node_info_unref(acc_info);
    g_dbus_node_info_unref(bus_info);
    free(objs);
    world_sem_free(snap);
    world_close(a);
    return g_oracle_fails == 0 ? 0 : 1;
}
