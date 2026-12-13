<!--
freshness: { owner: "oldaying", reviewed: "2026-12-12" }
-->

# ADR-0065: the packaging surface lands — make lib / install / uninstall + planex.pc (prefix-relative) + cmake install rules (audit gap A5 closed: downstream can finally consume Planex as an installed library)

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is
**Proposed**. Upon acceptance, the status becomes **Accepted** and the
file moves from `decisions/proposed/` to `decisions/accepted/`. The
current authoritative status is in the `## HISTORY` log and the lifecycle
subdirectory under which the file is filed.

Date: 2026-12-12

## When to use this decision

This decision applies to the consumption side of the library: how a
downstream app obtains headers, the archive, and linker flags when
Planex is installed on a system rather than vendored into a source
tree. It governs `make lib / install / uninstall`, the `planex.pc`
template, and the CMake install rules.

## When NOT to use this decision

Not applicable to the vendored-consumption style (add `src/ include/`
to a project directly — unchanged, still supported), nor to any
shared-library (.so) packaging with SONAME versioning — Planex ships
a STATIC archive by this decision; a shared-lib flavor with ABI
versioning needs its own ADR when the API stabilizes.

## Status

Proposed

## Context

The 2026-12-12 content audit registered "no install target, no .pc
file, no versioned artifact" as gap A5: without an install surface a
downstream cannot consume Planex as a system library at all — every
consumer must vendor the tree. The audit baseline: GTK/Qt/FLTK all
ship pkg-config files and install layouts (the freedesktop.org
pkg-config convention). The version bump 0.8.0 → 0.10.0 lands in the
same batch (the v0.10 clipboard surface of ADR-0064 is the
user-visible feature level; glossary + planex.h bump together so the
doc-freshness gate's glossary==planex.h invariant holds).

The development run found two REAL defects before shipping (the
consumer test as falsifier):

1. **Header self-sufficiency**: `planex.h`'s inline `px_sleep_ms`
   uses `nanosleep`, which plain `-std=c17` consumers cannot see
   (no `_POSIX_C_SOURCE`) — inside the repo every compile line
   happens to work because the Makefile's flags are richer. The
   header now requests `_POSIX_C_SOURCE 199309L` itself when absent
   (marked so it can be retired). This is the install-consumer
   contract: a public header must compile under the plainest
   standard flags a downstream will realistically use.
2. **Include-path convention**: headers cross-include as
   `"planex/fb.h"`, so the install layout must place headers under
   `$PREFIX/include/planex/` and consumers compile with
   `-I$PREFIX/include` (NOT `-I$PREFIX/include/planex`). First
   attempt got this backwards (installed into include/ directly and
   pointed Cflags at include/planex) — the consumer test failed, the
   layout was corrected to the standard convention.

## Decision

1. `make lib` builds `build/libplanex.a` (core + backend objects);
   `make install PREFIX=...` installs headers to
   `$PREFIX/include/planex/`, the archive to `$PREFIX/lib/`, and the
   generated `planex.pc` to `$PREFIX/lib/pkgconfig/`; `make uninstall`
   removes exactly those. `PREFIX ?= /usr/local`.
2. `misc/planex.pc.in` is the template; `@VERSION@` substituted at
   install (make sed; cmake `configure_file ... @ONLY`). The prefix
   is `${pcfiledir}/../..` — the installed pc file relocates with its
   tree (relocatable installs; the freedesktop convention).
3. Libs line records the x11 flavor's link set (`-lX11 -lXext -lm`)
   — the documented limitation (the pc describes the x11 install
   flavor; a win32/cocoa install rewrites it the way BACKEND_LIBS
   does). Honest corner, documented in the template comment.
4. CMakeLists gains the install rules (archive + header dir +
   configured pc), matching the make layout exactly.
5. Version 0.8.0 → 0.10.0 in planex.h (MAJOR/MINOR/PATCH +
   string), glossary.md's "Applies to" bumped in the same commit —
   the doc-freshness gate's version-pairing invariant is the
   enforcement.

Essence Check: **Engineering decision, no essence impact.** See
Alternatives Considered. Paradigm Check: Not paradigm-level — no
default re-assignment. See Alternatives Considered.

## Consequences

### Positive
- Downstream consumption without vendoring: `pkg-config --cflags
  --libs planex` works after install (verified end-to-end in this
  batch: a consumer .c compiled with ONLY the pc flags + the
  installed archive, linked, ran under Xvfb, clipboard round-trip
  PASS).
- The header self-sufficiency fix benefits every consumer, vendored
  or installed (plain -std=c17 now compiles the public header).
- Relocatable prefix keeps an installed tree movable.

### Negative
- The pc file hardcodes the x11 link flavor (documented; win32 and
  cocoa installs would each need their own line — nobody installs
  those flavors yet).
- Static-only: no .so, no SONAME, no ABI contract yet — apps must
  relink on any rebuild (the pre-1.0 reality; a shared-lib ADR is
  explicitly future work).

### Neutral
- FreeType/fontconfig are NOT in the pc Libs line: the archive
  references them only when compiled with the optional flags, so
  the consumer adds them when its build enables the same options
  (the optional-dependency stance stays per-consumer).

## Refutation Criteria

This decision is wrong if the consumer test fails on any platform
it claims: `cc -std=c17 consumer.c $(pkg-config --cflags planex)
$PREFIX/lib/libplanex.a $(pkg-config --libs x11 xext) -lfreetype
-lfontconfig -lm` must compile, link, and run clean (this batch's
/tmp consumer program is the executable spec — its failure mode
was the falsifier that caught both defects above). The ADR that
replaces this one must cite which leg failed.

## Regression Clause

If a successor reopens packaging, the `$PREFIX/include/planex/` +
`-I$PREFIX/include` layout survives (consumers' include lines are
frozen contract); a successor may only change it by naming the
migration cost and shipping a compatibility window. The
header-self-sufficiency rule (public headers compile under plain
-std=c17) survives unconditionally — it is not packaging-specific.

## Alternatives Considered

1. **Vendoring only (no install).** Rejected: audit gap A5; every
   peer ships an install surface; the repo's own docs encourage
   system use.
2. **Shared library + SONAME now.** Rejected for this ADR: pre-1.0
   ABI churn makes an ABI contract a lie; static archive is the
   honest artifact until the API stabilizes (GTK/Qt shipped static
   flavors for years).
3. **Hardcoded /usr/local prefix in the pc.** Rejected:
   `${pcfiledir}`-relative keeps relocatable installs working (the
   freedesktop convention's own recommendation).

## Validation

The consumer program (built with ONLY the pc-file flags + installed
archive, plain -std=c17) compiled, linked, and ran PASS under Xvfb
in this batch's tree — including the clipboard round-trip, proving
the archive carries the full new surface. The two development-run
defects it caught (header feature-macro, include-layout) are the
record that the falsifier worked before shipping.

## CAVEATS

The install layout is Unix-shaped (include/, lib/, share/pkgconfig) — Windows MSVC consumers get the headers and import lib but no pkgconfig path. Version is stamped from the Makefile's single source; a tarball built outside git uses the fallback string. The make and cmake tracks must stay in lockstep — drift between them is a packaging regression by definition.

## Known issues

1. No CMake config-file (find_package(planex)) yet — consumers use pkgconfig or the raw header path; the config-file mode is a successor surface. 2. `cmake --install` with a prefix that already contains an older install does not version-check: manual clean is the operator's job.

## Paradigm Check

### P1. No re-assignment: packaging is a build-layer concern; the decision documents where artifacts land, it does not move code between layers.
### P2. Escaping to the build system (make + cmake) is inherent — the deliverable IS the installed tree; there is no in-repo code to point at.
### P3. One surface, two rungs (make install, cmake --install) — the lockstep check is the polymorphic test that both rungs serve the same layout.
### P4. The invariant is the layout contract: `include/planex/*.h`, `lib/libplanex.a`, `lib/pkgconfig/planex.pc`. Both tracks must produce it byte-for-byte (modulo mtime).
### P5. Trade-off: single-track (make only, simpler) vs dual-track (make + cmake, what contributors expect). Dual won; the cost is the lockstep check that must run in CI forever.
### P6. Falsifiable: `cmake --install` into a scratch prefix and diff against the make install — any difference is a refutation leg firing.
### P7. The packaging claim is exactly what the two tracks can produce today; no claim about future package-manager integration (deb/rpm) is made.

## References

- GNU Coding Standards §7.2 (DESTDIR/prefix semantics) — the prefix contract the install target implements.
- pkg-config(1) — the .pc search-path conventions the installed planex.pc follows.
- Planex Makefile install target (the single-source version stamp) and CMakeLists.txt §Install — the two tracks this ADR keeps in lockstep.

## HISTORY

- 2026-12-12 — Proposed (audit gap A5; landed with version bump
  0.8.0→0.10.0 in the same batch).
