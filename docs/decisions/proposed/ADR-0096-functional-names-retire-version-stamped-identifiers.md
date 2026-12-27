<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0096: Functional names — version-stamped identifiers retire from the shipping tree (the kernel-face rename v6_→px_tape_, five mislabeled suites return to CI, the missing tags land)

## Status

Proposed (executed in the same commit — the naming audit, the rename, and
the coverage correction land together; promotion to Accepted follows the
ADR-0024 procedure)

## Context

A tree audit asked one reader-question: *does any of this look like the
kind of tree a top project ships?* Measured, four findings — every one of
them a version number doing a job that belongs to git, to the changelog,
or to nothing at all:

1. **The kernel face answers to a retired generation number.** 491
   occurrences of `v6_` / `V6` across 16 files — `v6_tape_fold`,
   `V6Entry`, `V6_PHYSICS` — in the SHIPPING header
   (`include/planex/tape_kernel.h`). The prefix's own header comment
   records its rationale: symbol-collision avoidance against the
   quarantined `conv/tape/c` leg in a differential binary. ADR-0058
   retired that leg whole — the collision partner no longer exists, and
   the prefix survived its own reason. Every consumer now reads a
   namespace named after an internal prototype generation they never
   saw. The top-project convention is uniform here: the Linux kernel
   keeps one `kernel/` tree with the version in the top-level `Makefile`
   (`VERSION`/`PATCHLEVEL`/`SUBLEVEL`), CPython keeps
   `Include/patchlevel.h`, SQLite keeps `SQLITE_VERSION` in one header —
   **no first-rank C project ships source identifiers named after a
   prototype generation.**

2. **Version-stamped names carried wrong information, and the wrong
   information made a wrong decision.** ADR-0061a classified
   `test_v05_retire`, `test_v06_interaction`, `test_v07`, `test_v08`,
   `test_v3_prototype` as "the v0.x prototype stratum" and moved them out
   of the CI gate. Measured now: those suites test the CURRENT surface —
   `px_afford_compile_focus` and `px_key_intent` (the keyboard channel,
   ADR-0020/0034) are covered by `test_v08` **and nothing else in CI**;
   `px_declare_for` (3-place Relation) is covered by `test_v3_prototype`
   and nothing else. The suites were green at archive time (12/12,
   32/32, 21/21, 44/44 in f2ded49's verification line) and green now.
   The "prototype" label — carried by nothing but the version number in
   the filename — evicted the only coverage of shipping features from
   the gate. This is the measured cost of version-stamped names: not
   aesthetics, wrong decisions.

3. **Four examples demonstrate current abstractions under a retired
   prototype's name.** `examples/v3_prototype_{actor,perlocution,
   interpretant,breakdown}.c` exercise `px_declare_for`,
   the Closure perlocution sub-API, the Perception interpretant
   sub-API, and the Breakdown abstraction — all shipping. The names
   promise archaeology; the content is a tour of the current surface.

4. **The tree promises tags it never cut.** `tests/MANIFEST` and
   ADR-0061a both point at tag `archaeology-suites-2026-12-12`
   ("freezing their last CI-green state") — the repository has ZERO
   tags. The changelog records seven releases (0.1.0 → 0.8.0); none is
   tagged. A release that exists only as a changelog heading is not
   reachable, not diffable, and not checkout-able — the version
   information that belongs in git was never put in git.

## Decision

1. **The kernel-face namespace renames to `px_tape_`** (functions),
   `PXTape*` (types), `PX_TAPE_*` (constants): `v6_tape_fold` →
   `px_tape_fold`, `V6Entry` → `PXTapeEntry`, `V6_PHYSICS` →
   `PX_TAPE_PHYSICS`, `v6_p_send` → `px_tape_proto_send`, and so on —
   the full map is the mechanical sed in the landing commit. The prefix
   names the thing (the planex tape-kernel face), not its birth
   generation. Registered in the deprecation registry as one renamed
   family; the migration one-liner is in UPGRADING.md.

2. **The five suites rename functionally and return to the CI gate**,
   correcting ADR-0061a's classification: `test_leak_retirement` (was
   test_v05_retire), `test_interaction_process` (was
   test_v06_interaction), `test_intent_compilation` (was test_v07),
   `test_keyboard_channel` (was test_v08), `test_meaning_extensions`
   (was test_v3_prototype). They enter `tests/MANIFEST`; the keyboard
   channel and the 3-place Relation regain gate coverage. ADR-0061a's
   Yoo-Harman N10 reasoning ("no failure history") was measured against
   suites whose only CI presence had just been removed — a suite evicted
   from the gate cannot fail in the gate; the criterion was circular.

3. **The four examples rename to the abstraction they demonstrate**:
   `relation_three_place`, `closure_perlocution`,
   `perception_interpretant`, `meaning_breakdown`.

4. **The law-battery injection headers rename to law-ID + function**:
   `tape_law_c6_constraint_fold.h`, `tape_law_c7_session_types.h`,
   `tape_law_c8_lod_strict.h`, `tape_law_c9_suchman_control.h`,
   `tape_law_c10_sacred_frame.h`. The law IDs C1–C11 remain (they are
   battery identifiers, like ADR numbers); the function words retire the
   "kernel generations" misreading that the bare `tape_c6.h`…`tape_c10.h`
   sequence invited.

5. **The naming rule is codified** in
   `docs/concepts/state/versioning.md`: source identifiers, filenames,
   and build targets are functional, never version-stamped. Version
   numbers live in exactly three places: git tags, the changelog, and
   package metadata. The three doc number systems (document version /
   Part / release) are unaffected — this rule is about CODE.

6. **The promised tags land, and only where the anchor is real.**
   `archaeology-suites-2026-12-12` is cut at 994e1d2^ — the last state
   in which the five suites stood in the CI gate, which is the state
   ADR-0061a said it was freezing. Release tags land where a cut commit
   is identifiable: `v0.4.0` → 4db6e6c ("v0.4.0: Feedback"), `v0.6.0`
   → fba5dfb ("v0.6.0: cut the release"), `v0.7.0` → 09dc5e7
   ("chore(release): v0.7.0 cut"). **No retroactive tags for 0.1.0,
   0.2.0, 0.3.0, or 0.8.0**: the early changelog was consolidated
   retroactively (all four version headers entered history in the
   0.4.0 commit) and the tree was written in bursts — no commit is
   identifiable as any of those cuts, and an invented anchor is fake
   precision. Normative from here: **every future release cuts its tag
   at release time, in the release commit.**

## Alternatives Considered

- **Keep `v6_` (rename nothing).** Rejected: the prefix's stated
  rationale is dead (finding 1); the cost is already measured (finding 2).
- **Compatibility macros (`#define v6_tape_fold px_tape_fold`).**
  Rejected: the kernel face is not the Stable-class surface (that is
  `planex.h`'s seven abstractions, untouched here); pre-1.0, and the
  registry's own Experimental class explicitly permits shape changes
  without a window. Macros would preserve exactly the confusion this
  ADR retires.
- **Rename files only, keep the `v6_` symbols.** Rejected: half the
  finding. The symbol prefix is the larger surface (491 sites) and the
  one consumers actually type.
- **Delete the five suites instead of re-admitting them.** Rejected on
  the coverage measurement: they are the only gate for the keyboard
  channel and the 3-place Relation. Deleting coverage to fix naming
  confuses the two problems.
- **Tag 0.1.0–0.3.0/0.8.0 at best-guess commits.** Rejected: a tag is
  a claim that this tree was the release. Guessing anchors manufactures
  history; the honest record is Decision 6's registered absence.

## Consequences

- Kernel-face consumers (out-of-tree users of `tape_kernel.h`) apply
  the UPGRADING.md one-liner; the seven-abstraction surface
  (`planex.h`, `px_*`) is byte-identical — the Stable class is
  untouched.
- CI runs five more suites per push (all sub-second; measured in the
  landing commit).
- The battery, bench, fuzz, and coverage targets follow the renames
  mechanically (same commit).
- `docs/reference/api.md`, `REPOSITORY_MAP.md`, `testing.md`, the
  roadmaps and concept docs that name the suites/examples by their old
  names are updated in the same commit — the link gate and the
  enum-claim gate hold them to the new names.

## Validation

- Both build tracks green from a clean tree (`make` 41/41 → with the
  re-admitted suites, the manifest count grows accordingly; cmake
  ctest green).
- `make tape-battery` — 113 laws, ALL LAWS VERIFIED (the law-header
  renames change file names, not law bodies).
- The full local gate battery green, including `check_build_sync`
  (both tracks list the renamed suites/examples), `check_links` (no
  dangling old-name links), `check_deprecation_registry` (the renamed
  family is registered), `check_adr_lifecycle` (this ADR's state/dir
  match), and the enum-claim check (every `PX_TAPE_*` mentioned in
  checked docs exists on the machine surface).
- `grep -r "v6_\|V6" src/ include/ tests/ examples/` returns zero
  hits on the shipping tree (historical prose in ADRs, the changelog,
  `docs/concepts/history/`, and frozen research docs retains its
  mentions — those records are immutable and describe their own time).

## Refutation Criteria

This ADR is falsified if any of the following lands:

1. A `v6_`/`V6` identifier survives in `src/`, `include/`, `tests/`,
   or `examples/` after this commit — the rename was not total.
2. The keyboard channel or the 3-place Relation regresses in CI
   because its suite is absent again — the coverage correction was
   cosmetic.
3. A future release lands without its tag — Decision 6's normative
   rule is not being followed.
4. A version-stamped filename or symbol enters the shipping tree
   again and no gate objects — the codified rule has no enforcement
   path.

## Regression Clause

The rename is atomic in one commit (files, build systems, docs, tags).
If CI reds on the landing push, the whole commit reverts — no partial
rename may stand, because a half-renamed tree has two names for one
thing, which is worse than either name alone.

## CAVEATS

- **Immutable records keep their history.** ADRs, the changelog's
  historical entries, `docs/research/`, and `docs/concepts/history/`
  still say `v6_` where they said it — they describe their own time and
  are not rewritten by this ADR (the RFC/PEP immutability discipline
  the ADR corpus already follows).
- **Frozen strata keep their lineage names.** `instruments/intentflow/`
  (`ifl_`, `if5_`, `test_v5_*`, `test_v5c_*`) is the frozen
  differential baseline ("extend, never alter"); its `v5` is the
  derivation-lineage number, not a release version, and renaming a
  frozen baseline would break the differential gates that read it.
- **Law IDs stay.** C1–C11 are battery identifiers (like ADR numbers);
  Decision 4 renames files, not the law numbering.

## Known issues

- 0.1.0/0.2.0/0.3.0/0.8.0 have no tags, by registered decision
  (Decision 6). If a future audit identifies a real cut anchor, the
  tag may land with its evidence.
- The examples' `.expected` golden files are unaffected (the four
  renamed examples have none).

## HISTORY

- 2026-12-28 — Filed and executed in one commit: the kernel-face
  rename, the five-suite CI re-admission, the example/law-header
  renames, the versioning.md rule, the archaeology tag, and the three
  release tags.

## References

- Linux kernel top-level `Makefile` (`VERSION`/`PATCHLEVEL`/`SUBLEVEL`)
  — one canonical version site, functional tree names.
  <https://github.com/torvalds/linux/blob/master/Makefile>
- CPython `Include/patchlevel.h` (`PY_VERSION_HEX`) — version in
  metadata, not in identifiers.
  <https://github.com/python/cpython/blob/main/Include/patchlevel.h>
- SQLite `sqlite3.h` (`SQLITE_VERSION`) — same pattern.
  <https://www.sqlite.org/c3ref/libversion.html>
- Semantic Versioning — version as metadata for releases.
  <https://semver.org/>
- ADR-0056 (the band kernel ships from `src/`), ADR-0058 (the `conv/`
  retirement that orphaned the `v6_` rationale), ADR-0061a (the
  archiving this ADR corrects), ADR-0093 (the deprecation-cycle system
  this rename registers under).
- Keep a Changelog — the release record that tags point at.
  <https://keepachangelog.com/>

## Paradigm Check

### P1. No layer moved: a namespace rename inside the existing kernel face, file renames, manifest entries, tag objects; the seven-abstraction surface and src/ plane structure are untouched.
### P2. No new platform escape: sed, git mv, annotated tags — the platform's own tools.
### P3. Every rung identical: both build tracks consume the same suite names from the same manifest; the kernel face has ONE prefix everywhere (no per-backend dialect).
### P4. The invariants each have a leg: zero-hit grep for the old prefix; the re-admitted suites in the manifest; the tags point at the anchors named in the Decision.
### P5. The trade-off is named: no compat macros (Alt: keep a `v6_` alias header — rejected as preserving the confusion); no guessed anchors (Alt: best-effort tags for all seven releases — rejected as manufacturing history).
### P6. Falsifiable: any surviving `v6_` identifier, any re-eviction of the keyboard-channel suite, any untagged future release — each refutes a numbered Decision.
### P7. Claims exactly what shipped: 491 identifier sites renamed, 14 files renamed, 5 suites re-admitted, 4 tags cut (3 releases + the promised archaeology anchor), 4 releases deliberately untagged with the reason registered.
