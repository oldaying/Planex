# ADR-0080: the CMake config-file mode — find_package(planex) for consumers

## Status

Proposed (v0.10.1)

## Context

ADR-0065 (the packaging surface) registered, in its Known issues #1:
*"No CMake config-file (find_package(planex)) yet — consumers use
pkgconfig or the raw header path; the config-file mode is a successor
surface."* The 2026-12-13 cycle had closed ADR-0076..0079; this is
the fifth post-restoration surface, chosen because the CMake track
now installs reliably (the restoration fixed the track end-to-end)
and the export machinery is the one packaging piece still missing.

## Decision

Install a proper CMake config package beside the existing pkgconfig
file (ADR-0065's layout is unchanged — `lib/cmake/planex/` is
additive):

- `planexConfig.cmake` — hand-written (file(WRITE), not
  configure_file'd) so `${CMAKE_CURRENT_LIST_DIR}` survives verbatim
  and the consumer's CMake expands it against ITS install prefix.
  It `find_dependency`s the optional deps QUIETly first: CMake
  propagates a STATIC lib's PRIVATE deps as `$<LINK_ONLY:...>` in
  the export, so the consumer environment must provide those
  targets (Freetype, fontconfig, harfbuzz, fribidi) — absent deps
  were absent at build time too and the lib degrades without them,
  so QUIET is the honest mode.
- `planexConfigVersion.cmake` — write_basic_package_version_file,
  SameMajorVersion.
- `planexTargets.cmake` — install(EXPORT) with NAMESPACE planex::
  and the target's real name: `planex::planex_lib`. In-tree aliases:
  `planex::planex` (short) and `planex::planex_lib` (export name).

Two lockstep bugs fixed on the way:
- `OUTPUT_NAME planex`: the CMake track was installing
  `libplanex_lib.a` (the target name) while the make track installs
  `libplanex.a` — the ADR-0065 byte-for-byte layout contract was
  broken from the start.
- `INTERFACE_INCLUDE_DIRECTORIES`: `PUBLIC include` leaked the
  source dir into the export ("prefixed in the source directory");
  now the standard `$<BUILD_INTERFACE:...>` / `$<INSTALL_INTERFACE:...>`
  split, and the optional deps' headers are PRIVATE (the public
  headers expose no FreeType types).

## Alternatives Considered

1. **pkgconfig only (the status quo).** Rejected per ADR-0065's own
   registration: CMake-first consumers want imported targets, not
   flag strings; two packaging idioms is one too many to hand-roll.
2. **CMakePackageConfigHelpers' CONFIGURE_PACKAGE_CONFIG_FILE.** It
   solves the same expansion problem with @ONLY placeholders; the
   hand-written file is fewer moving parts for a two-line body —
   same result, less machinery.
3. **Export under a renamed alias (`planex::planex`).** Rejected:
   NAMESPACE prefixes the target's real name; renaming the target
   itself would churn every in-tree add_executable. The export name
   is `planex::planex_lib`, the short alias stays in-tree.

## Consequences

`cmake --install` gains `lib/cmake/planex/` (3 files). Consumers:
`find_package(planex 0.10 REQUIRED)` then link
`planex::planex_lib`. The ADR-0065 layout contract now includes the
config dir on the CMake track; the make track is unchanged (pkgconfig
only there — the make track never promised config files).

## Validation

A real consumer project, verified three ways: locally (full round:
install to prefix, configure with CMAKE_PREFIX_PATH, build, run —
prints `consumer ok: width=16`), and as a CI leg in the linux-cmake
job (the same script, failing on any export regression: missing
targets, wrong lib name, absolute paths).

## Refutation Criteria

This decision is wrong if: the consumer leg fails on a clean
runner (export regression — the three named shapes); the installed
lib name diverges from `libplanex.a` again (lockstep breach); or
`planexConfig.cmake` expands any path against the BUILDER's
environment (the configure_file bug this ADR explicitly replaced).

## Regression Clause

A successor may add versioned components (COMPONENTS in
find_package), a shared-library variant, or CMake config for the
make track's layout. The lockstep invariant (installed lib name and
header layout identical across tracks) survives unconditionally;
`${CMAKE_CURRENT_LIST_DIR}` must never be expanded at build time.

## CAVEATS

SameMajorVersion: a 0.11 consumer may reject a 0.10 install —
intended for a v0.x library where the minor IS the interface unit.
Windows installs `lib/cmake/planex` identically (vcpkg consumers get
it for free); the pkgconfig file remains for non-CMake consumers.

## Known issues

1. The config find_dependencies are QUIET: a consumer with FreeType
   installed gets a full-rung lib; one without gets the degraded
   lib the builder shipped — per-build truth, never a consumer-side
   surprise, but a consumer wanting to FORCE the full rung must
   find_package(Freetype) BEFORE find_package(planex) and cannot
   (QUIET here is build-truth-faithful; forcing is a successor's
   question).
2. `$<LINK_ONLY:...>` propagation means the export names FreeType's
   target even when the builder had none (CMake's static-PRIVATE
   mechanics, not a planex choice) — the QUIET find_dependency
   covers both cases; documented so nobody "fixes" the export by
   hand.

## HISTORY

- 2026-12-13: proposed (fifth post-restoration surface; closes
  ADR-0065's Known issue #1 registration).

## References

- ADR-0065 (the packaging surface) — the registration this closes;
  the lockstep layout contract this ADR extends.
- CMake documentation, install(EXPORT) — the target-export machinery
  and the static-PRIVATE `$<LINK_ONLY>` propagation this design
  accounts for.
- CMakePackageConfigHelpers — write_basic_package_version_file
  (the version file) and the @ONLY alternative (rejected above).

## Paradigm Check

### P1. No re-assignment: packaging stays in the build layer; this ADR adds an install artifact, it moves no code between layers.
### P2. The escape is inherent (same class as ADR-0065): the deliverable IS the installed tree plus its metadata — there is no in-repo code to point at.
### P3. One surface, two consumers (pkgconfig, config-file); the CI consumer leg is the polymorphic test that the exported form behaves like the in-tree form.
### P4. The invariants: the installed lib name is libplanex.a on both tracks (lockstep); the consumer's find_package works against ITS prefix (the ${CMAKE_CURRENT_LIST_DIR} rule). Both machine-checked.
### P5. Trade-off: hand-written config vs CMakePackageConfigHelpers' machinery. Hand-written won on part count for a two-line body; the helper is the right choice the day the body grows.
### P6. Falsifiable: the CI consumer leg fails on any export regression; the Refutation Criteria name the three shapes (missing target, wrong name, absolute path).
### P7. Claims the config-file install and the lockstep name; no claim about forcing the full rung from the consumer side (Known issue #1's documented boundary).
