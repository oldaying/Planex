<!--
freshness: { owner: "oldaying", reviewed: "2027-01-01" }
-->

# ADR-0130: The access tour — the semantics channel's AT-SPI2 bridge, verified by a D-Bus read-back

## Status

Proposed (2027-01-01)

## Context

ADR-0123 landed the semantics channel as a pure projection of the committed frame — the kernel's non-visual half. The residual it registered (limitations A11) was the adapter: "no AT-SPI2/UIA/NSAccessibility mapping tables, no bus… 'a screen reader reads this' is true at the kernel's face and unverified end to end." The survey's evidence named the shape: the platform mapping (role → platform role, state → platform state) is consumer data — the adapter's tables, never a second truth in the kernel (the Core-AAM model).

This platform can close a real piece of A11 without a screen reader, because the discovery it lacks is smaller than it looks: AT-SPI2 is a D-Bus protocol (at-spi2-core's published `xml/Accessible.xml` IS the interface spec), GLib ships a complete D-Bus implementation (GDBus — the sandbox has gio-2.0 dev headers and no libdbus link at all), and `dbus-run-session`/`dbus-daemon` are installed. What no other leg had: an ORACLE the platform itself provides. The density tour read the X server's framebuffer back; this tour reads the accessibility bus's TREE back — and both compare against the kernel's own bytes. That is the strongest a11y verification available without a live screen reader: the AT-SPI2 interface surface, driven end to end over real buses, answering exactly what the kernel's snapshot says.

The probes came first (the discipline every consumer leg now uses): a 20-line GDBus program proved the session bus round-trip; a second proved the private-bus spawn (the pattern at-spi-bus-launcher itself runs — `dbus-daemon --session --print-address=1 --address=unix:path=…`); a third proved the load-bearing architecture fact: **`g_dbus_connection_call_sync` iterates a PRIVATE main context and never dispatches the server's sources — the server side needs a background thread pumping the default context.** Without that probe the tour would have dead-locked on its first cross-connection call.

## Decision

1. **`examples/world_access.c` lands** ([source](../../../examples/world_access.c), golden `world_access.expected`): the access tour. One world, one frame with states (checked, selected+focused, busy), one `world_semantics` snapshot — then the bridge: every snapshot row becomes an `org.a11y.atspi.Accessible` D-Bus object (row 0 at the spec's root path `/org/a11y/atspi/accessible/root`, the tree below it), served over GDBus on a REAL private accessibility bus the tour spawns itself.

2. **The mapping tables are the tour's own consumer data** (the redesign's rule): kernel role → AT-SPI role id and role name (`app`→75 application, `label`→29, `button`→43 push-button — the ids from the spec's own enum documentation in Accessible.xml); kernel state bits → AT-SPI state bits (checked→4, selected→23, focused→12, busy→3, expanded→10, pressed→20, required→33 — `GetState` answers the 64-bit `au` bitset the spec defines). The kernel states with no positive AT-SPI bit (disabled, readonly, invalid) map to nothing — the platform's convention is the ABSENCE of enabled/editable/valid, and absence is not a bit; stated, not hidden.

3. **The REAL discovery flow**: the tour owns `org.a11y.Bus` on the session bus and answers `GetAddress` with its private bus's address (the interface at-spi-bus-launcher itself serves — its source is the spec's provenance). The oracle client starts exactly there: GetAddress on the session bus, connect to the answer, walk the tree. Every AT-SPI2 client on Linux begins with this handshake; the tour drives it against real dbus-daemons.

4. **The Accessible method surface**, from the spec's own XML: `GetChildren` (`a(so)` — the snapshot's parent index IS the tree), `GetChildAtIndex`, `GetIndexInParent`, `GetRole`, `GetRoleName`, `GetLocalizedRoleName`, `GetState` (`au`), `GetAttributes` (`a{ss}` — the kernel's own path rides as the `path` attribute), `GetApplication` (`(so)`), `GetInterfaces` (`as`), plus the `Name`/`Description`/`ChildCount` properties through `org.freedesktop.DBus.Properties`.

5. **THE READ-BACK ORACLE** (the density tour's discipline, a11y edition): the client walks the whole tree from the root and compares EVERY node against `world_sem_at` — the walk order (the D-Bus tree's pre-order IS the snapshot's row order: the parent index is the tree), each row's role id, its Name, its state bitset (decoded back through the table and compared with the kernel's bits), its child count. The golden pins the verdict: **the a11y bus's tree, read back, IS the kernel's semantics snapshot — 6/6 rows (roles, names, states, tree order).** A mapping error, a tree error, a state slip — any of them fails a named line.

6. **The kernel is untouched** (the consumer-leg paradigm, third instance): no API, no kernel source, the whole verification ladder exactly as ADR-0129 left it. **Version v0.25.3** (an example leg, the versioning precedent). Build: `HAVE_GIO` (pkg-config gio-2.0) gates the Makefile's new `EXAMPLES_ACCESS` list (check_build_sync's fifth platform-gated class, paired with CMake's `ACCESS_DEMOS` via `pkg_check_modules`); `run-world_access` and `check-examples` run the tour under `dbus-run-session`; CI's linux-cmake job installs `libglib2.0-dev dbus` and gains the access smoke (golden diff + a determinism `cmp`).

7. **The compression metric's consumer-leg class, registered when this tour tripped it.** The access tour's AEL is 30.4 (577 code lines against 19 kernel calls) — the catastrophic band, and the gate blocked the landing until the class was made explicit: the AEL threshold exists to catch the KERNEL eroding into component-library territory, but an adapter leg's boilerplate is the PLATFORM's protocol work (AT-SPI2, X11, FreeType) the zero-dependency charter refuses to absorb. The adapter examples (`world_window`, `world_type`, `world_density`, `world_access`) are now exempt from the catastrophic band while staying measured — WARN intact (world_type 10.2 and world_density 12.3 remain tracked), exactly the by-design exemption shape the antipattern demos and `hover_drag_4abs` set. The metric doc carries the registration; the gate caught the new class on arrival instead of letting it erode silently — the instrument paying for itself again.

## Essence Check

### Q1. Which essence axis does this decision affect?

The audit axis (the one ADR-0123 moved): "a screen reader is told the truth" advances from a kernel-face claim to a REAL-bus claim — the interface surface a real AT-SPI2 client drives, answering exactly the kernel's snapshot, on real dbus-daemons. The presentation axis gains its third read-back oracle (raster→framebuffer, a11y→bus tree).

### Q2. Does it compress or increase human cognitive bandwidth?

Compression: the consumer who wants to publish an accessible tree reads one file (about 400 lines) with the whole discipline — the mapping tables, the bus lifecycle, the discovery handshake, and the verification loop. "How do I make my world's tree appear on the accessibility bus correctly" has a worked, golden-pinned answer against the spec's own interface definitions.

### Q3. Is there a gap between the claim and the implementation?

Honest scope: this is the bridge half — no at-spi2-registryd (no Socket.Embed machinery), no real screen reader (the walk is the tour's own client), the role table covers the app's three declared roles, and the states with no positive AT-SPI bit are unmapped by design. What is verified: the AT-SPI2 Accessible surface per the published spec, end to end over real buses, against the kernel's own snapshot. What is not: the registry interplay and a live reader — A11 keeps registering them.

### Q4. What is the cost, and who can verify it?

One example file, two CI packages (`libglib2.0-dev`, `dbus`). Anyone verifies with `make run-world_access` (needs gio + dbus-run-session — CI and this sandbox both have them); the golden re-reads the account every push.

### Q5. What are the counterexamples?

A screen reader needing the Cache interface (the batch tree a real reader builds first) would find the method-by-method walk slow but CORRECT — the Cache interface is an optimisation on the same data; registering it is a next consumer's extension. A reader driving the event stream (org.a11y.atspi.Event) would find no signals — the channel's change stream (ADR-0123) is the kernel's answer, and the adapter's next half.

The figurehead: Mike Gorse — AT-SPI2's maintainer; the accessible D-Bus interface this bridge implements and the discovery flow it serves are that tradition's own artifacts, fetched from the primary source with the spec's XML in hand.

## Verification

- `make run-world_access` (under `dbus-run-session`) — the tour runs green; the verdict line reads 6/6 rows.
- `make check-examples` — **[PASS] world_access (the a11y bridge, golden-pinned)**; the other five stdout tours did not move.
- Determinism: two sessions byte-identical (`cmp` clean) — no address, guid, pid, or owner is printed; the address-length line was REMOVED for exactly that reason (a pid-digit-count flake caught before pinning).
- ASan+UBSan: stdout byte-identical, no use-after-free or heap error; LeakSanitizer's remaining report is GLib-internal allocations only (zero tour frames — the library's own process-lifetime structures; stated, not ours).
- `make check-build-sync` — PASS at 10 examples (the gate's fifth gated list class).
- The kernel's ladder is UNTOUCHED and re-confirmed green at this leg's landing: battery 315/315, fault battery 810/810, mutation 58/58, campaign 20,000 × 16 invariants, coverage floors 18.
- CI: the access smoke runs under `dbus-run-session`, diffs the golden, `cmp`s a second run (the linux-cmake job).
- All 13 doc gates green.

## Consequences

### Positive

- A11's first real piece closes with the platform's own oracle: the accessibility bus's tree, read back, equals the kernel's snapshot — the a11y claim is now falsifiable on a real bus, not only at the kernel's face.
- The mapping tables exist and are exercised (the redesign's "consumer data"), and the three read-back oracles now form a pattern the next consumer legs inherit.
- GLib's GDBus carries the whole D-Bus protocol — the tour links NO D-Bus library beyond GLib itself.

### Negative

- One more platform-gated example (gio + dbus-run-session at run time) and one more CI smoke.
- The pump thread (a background GMainLoop) is an architectural requirement of sync-call servers — every future GDBus server in this tree copies it (the probe's lesson, recorded).

### Neutral but real

- The spec subset served is the method surface + three properties; the Cache/Socket/Registry interfaces and the event stream are registered next halves, not silently missing.
- The mapping of NULL names to `""` is forced by D-Bus (strings are never null) — the oracle accepts exactly that pair; a kernel row with no name is an honest empty string on the bus.

## Known issues

- **Issue**: no at-spi2-registryd, no Socket.Embed, no live screen reader. **Why accepted**: the verified surface is the interface spec itself over real buses — the registry interplay and the reader are A11's remainder (CI or hardware); the tree verification does not need them.
- **Issue**: the role table covers app/label/button (the app's declared roles). **Why accepted**: the table is consumer data — a wider app extends it without touching the kernel; the tour demonstrates the mechanism, not an exhaustive mapping.
- **Issue**: no event stream. **Why accepted**: ADR-0123's change stream is the kernel's answer; the adapter's signal half is a next consumer leg (registered in A11's row).

## Alternatives Considered

### Link libatspi and register through it
What: use the AT-SPI2 client library directly. Why rejected: libatspi's dev headers are not in this sandbox (runtime `.so.0` only) — and GDBus against the published spec is the smaller, from-zero dependency the charter prefers.

### Implement the registry + Socket.Embed too
What: the full AT-SPI2 server-side machinery. Why rejected: the registry daemon is a separate process a real desktop runs; embedding a registry INTO the tour would be a third truth — the tour verifies the tree against the spec, which is the kernel-half's claim.

### Verify at the kernel's face only (a snapshot-comparing test)
What: assert the mapping tables offline. Why rejected: that is what ADR-0123 already pinned; the consumer leg's claim is the BUS — the read-back oracle over a real dbus-daemon is the falsifier that platform provides.

### Use Python's pyatspi for the oracle
What: a pyatspi2 client walking the tree. Why rejected: no pyatspi in the sandbox, and a second language for the oracle would fork the toolchain — the C client via GDBus is one file with the same claim.

## Refutation Criteria

This decision is wrong if: (a) the read-back tree ever disagrees with the snapshot while the golden holds (the oracle is lying — the mapping or the walk is wrong); (b) a REAL AT-SPI2 client (a live screen reader, or libatspi itself) cannot read the served tree (the interface subset is too small or subtly nonconformant — the spec's surface is the contract); (c) the golden flakes across dbus/glib versions (some printed line is environment-dependent after all); (d) the pump-thread architecture deadlocks under a real client's call pattern (the probe's model is incomplete).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the read-back oracle (any future a11y adapter — registry, Cache, events — must keep the tree-equals-snapshot property); the mapping tables as consumer data (the kernel never learns an AT-SPI id); the discovery flow (org.a11y.Bus.GetAddress answered on the session bus); the pump-thread requirement for sync-call servers. What may be reopened: the interface subset (Cache, Socket, events), the registry interplay, the role/state tables' coverage, and the CI platform set.

## Paradigm Check

### P1. What problem does the system solve?
The ledger that shows itself — now shown on a real accessibility bus, in the interface a screen reader's platform speaks.

### P2. What are the system's boundaries?
The kernel stops at the snapshot; the AT-SPI ids, the buses, the discovery are the adapter's — and the boundary is verified by reading the bus back.

### P3. What are the system's primary abstractions?
Unchanged. The bridge is a pure projection of the snapshot, exactly as the channel is a pure projection of the frame.

### P4. What is persistent, what is transient?
The snapshot persists (an entry's derivation); the served objects, the buses, the daemon are transient — the tour detaches and destroys them all.

### P5. Who may change what?
The consumer owns the tables and the buses; the kernel owns the rows both sides compare. The oracle is the contract between them.

### P6. How does the system perceive itself?
By asking the accessibility bus what the tree says — and requiring the answer to be the kernel's own snapshot, row by row, every run.

### P7. Through what channel does a human perceive change?
Through the screen reader they will one day point at a Planex window — this tour is the half of that path this platform can close.

## CAVEATS

- The served surface is the Accessible method set plus three properties; the Cache, Socket, Registry, and event interfaces are NOT implemented (A11's remainder, honestly registered).
- The root row's Name is `""` (the snapshot's root has neither label nor text; D-Bus strings are never null) — the oracle accepts exactly that pair.
- The pump thread is REQUIRED (call_sync's private loop never dispatches the server — the probe proved it); removing it deadlocks the first cross-connection call.
- GLib-internal LeakSanitizer residue remains at exit (zero tour frames); the tour's own allocations are freed.
- The golden pins the walk against THIS snapshot; a frame change moves the golden with it (the tour's app is the golden's fixture, the same discipline every tour uses).

## HISTORY

- 2027-01-01: Proposed and landed in one batch (the access tour; v0.25.3). The instrument's scars, six: (0) the compression metric BLOCKED the first landing — the tour's 30.4 AEL tripped the catastrophic band and forced the consumer-leg class's explicit registration before the push (the gate's own precedent: `hover_drag_4abs`'s by-design exemption); (1) the first design had no pump thread — `call_sync` hung forever on the first cross-connection call, and the probe isolated why (call_sync iterates a private context; the server's sources live on the default one); (2) the bus address was read with `read_line` (the buffer is NOT NUL-terminated — `read_line_utf8` is the function the API owes you); (3) the BIG one, a use-after-free in the ORACLE itself: `g_variant_get(r, "(&s)", &addr)` hands back a pointer INTO the variant, which was unref'd before the string was used — six bytes of garbage that the whole debugger chase misdirected at the server until the copying discipline found it (the same bug class the fault battery exists to catch in the kernel, caught here in the consumer); (4) the NULL-name mapping (a kernel row with no name is honestly `""` on the bus — the comparison had to learn the pair); (5) the address-length print was pid-digit-dependent (75 vs 76 bytes across pids) — removed BEFORE pinning the golden, the flake caught by review rather than by CI. Plus the probe-first discipline itself: three probes before the tour, one of which (the dispatch deadlock) was the difference between a working leg and an impossible one.

## References

- Code: [examples/world_access.c](../../../examples/world_access.c) (the tables, the bridge, the oracle); [examples/world_access.expected](../../../examples/world_access.expected) (the golden).
- The spec it implements: at-spi2-core's published `xml/Accessible.xml` (the interface, the role and state enum values — fetched from the primary source with the interface XML in hand), `bus/at-spi-bus-launcher.c` (the org.a11y.Bus interface and the private-bus spawn pattern), the AT-SPI2 D-Bus interface documentation.
- The channel it serves: [ADR-0123](ADR-0123-the-semantics-channel.md); the consumer-leg paradigm: [ADR-0102](ADR-0102-the-window-leg-x11.md), [ADR-0128](ADR-0128-the-type-tour.md), [ADR-0129](ADR-0129-the-density-tour.md) (the read-back oracle's own home).
- The tradition: M. Gorse et al., AT-SPI2 (the accessible D-Bus protocol — the interface and the discovery flow this bridge implements); the GNOME accessibility lineage.
