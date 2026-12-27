# Planex Repository Map

> One page to read this repository's stratigraphy. Each top-level directory
> is a layer with its own era, responsibility, and exit condition. This
> repository is not one project — it is the complete stratigraphic record of a
> **falsification-driven research line**: paradigms evolve, old layers are not
> silently deleted — they are differential baselines and audit evidence, and
> every new layer proves itself against the old ones.

## One-line version

| What you want | Where |
| --- | --- |
| Architecture (the Acta kernel, since ADR-0097) + legacy band kernel + seven-abstraction surface | `src/` `include/` `tests/` |
| Demos and tutorials | `examples/` |
| Theory docs, ADRs, concepts | `docs/` |
| Research measurement data (append-only) | `instruments/intentflow/observations/` |
| Quality scripts (auditors/checkers) | `scripts/` |
| ~~Tape-paradigm research line~~ (retired whole, ADR-0058) | ~~`conv/`~~ (git history at 2ccdc65) |
| Paradigm strata of eras past (frozen differential baselines, CI payload) | `instruments/intentflow/baseline/` `instruments/intentflow/derivation/` |

## Stratum table

| Directory | Paradigm | Era | Size | CI | Status |
| --- | --- | --- | --- | --- | --- |
| `src/` `include/` `tests/` | **The Acta kernel (`src/acta/`, ADR-0097) is the architecture**; the band kernel + px_* seven-abstraction surface is the legacy face (superseded, removal leg scheduled) — both ship | 2026-11 → now | 18 src + 8 headers + 23 test files | ✓ main suites + tape-battery + test_acta (53 laws) | Active |
| `examples/` | — | through 2026-12-04 | 29 files | ✓ | Active |
| `docs/` | — | 58+ commits | 107 files | ✓ docs.yml | Active |
| `instruments/intentflow/observations/` | — | 3 commits | 6 files | — | Append-only |
| `scripts/` | — | 15 commits | ~20 files | ✓ callers + CI Gate 15 (check_adoption_quarantine — ADR-0054 quarantine) | Active |
| ~~`conv/`~~ | **Retired whole (ADR-0058): harvest total — the tape kernel ships from `src/` since ADR-0056, role mapping in ADR-0048; 9/9 + 35 laws green before deletion; files in git history at 2ccdc65** | 2026-12-08 → 2026-12-11 | 0 files | — | Retired out of the tree |
| ~~`v6/`~~ | **Dissolved (ADR-0056): the band kernel migrated into `src/` (tape_kernel.c + planex_surface.c + include/planex/tape_kernel.h), the law battery and bench promoted to `tests/`, the directory no longer exists** | ADR-0052→0056 | 0 files | ✓ its instruments live on as `make tape-battery` (113 laws) + ASan Gate 5 + nightly mutation baseline — **promoted into the shipping kernel** | Dissolved |
| `instruments/intentflow/baseline/` | Intent-flow (ifl_) | frozen by ADR-0025 | 12 files | ✓ **differential gate + golden** | Frozen baseline |
| `instruments/intentflow/derivation/` | Fifth derivation (if5_) | ADR-0026..28 | 39 files | ✓ 8 suites + differential | Frozen baseline |
| ~~`v4/`~~ | Four-abstraction clean-room re-derivation (**deleted from the tree by ADR-0057**, git history at e993588) | 1 commit | 0 files | ✗ | Retired out of the tree |
| `build/` | — | — | — | — | Artifacts, gitignored |

## Per-layer responsibilities

### 1. The shipping layer (band kernel, `src/` + `include/` + `tests/`)

The implementation of the paradigm the root `README.md` describes: the
band kernel (`src/tape_kernel.c` — entries, cursor, protocols, folds, LOD
ladder, attention ledger, arrangement) with the seven-abstraction public
surface ported onto it (`src/planex_surface.c` — Relation/Estimate/
Closure/Perception/px_loop/intent compilation/px_interaction), C17, zero
dependencies, stdout-only demos. `Makefile` and `CMakeLists.txt` govern
this layer (+ examples). Namespace `px_*` for the surface, `px_tape_*` for the
kernel face. **This is the current user surface.**

> The kernel's hot path is already optimized per ADR-0059: `px_tape_fold`
> went from an O(n) head scan to an O(window) direct slice (incremental
> fold p99 median 0.41ms → 0.25ms, −38.9%); the identity proof (108 laws
> + 41 core laws + 17 contract examples green) is on file in ADR-0059.

### 2. The retired research line (~~`conv/`~~, tape paradigm)

> Retired by ADR-0058 (git history at 2ccdc65). The harvest was total:
> the band kernel ships from `src/` (promoted by ADR-0056 from this
> line's own C leg), the 35-law verdicts live on in the shipping
> battery (113 laws), the derivation documents live in the ADR corpus.
> Nothing in the shipping tree references anything under the old path
> (grep-verified across Makefile/CMake/workflows/src/tests).

ADR-0035 onward: the conversation-kernel spike (`cnv_*`, C: session-type
uptake protocol, ADICO institutional grammar, repair chunks, blackboard
agenda — 9 test suites) plus the tape-paradigm proper (the Python
reference kernel as executable spec, the C leg, the TS leg, four
falsification experiments, deliverable reports and evidence logs).
**The whole line was retired from the tree; its harvest ships.**

### 3. The differential baseline layer (`instruments/intentflow/` — do not touch, do not delete)

This is the main source of the "messy repo" impression, but these are not
junk — they are CI load-bearing walls:

- `instruments/intentflow/baseline/` (`ifl_`, intent-flow vertical slice,
  ADR-0025): the **frozen differential baseline**. CI rule in writing —
  *extend, never alter* (V1/V9).
- `instruments/intentflow/derivation/` (`if5_`, fifth derivation,
  ADR-0026..0028): the promoted kernel arm, 8 test suites + the
  **differential master gate** (case-by-case comparison against the
  frozen baseline) + golden byte-compares (the calculator demo frames
  must equal `instruments/intentflow/derivation/client/tests/golden/`
  byte for byte).
- `instruments/intentflow/observations/` (the E-series recorded data,
  append-only; ADR-0028 F12).

Deleting them = tearing down the differential gate = v5's "no
regression" loses its evidence. Their mode of existence is "frozen in
place." See `instruments/README.md` for the naming law and the old→new
path resolver (ADR-0062/0063).

### 4. Retired layers (~~`v4/`~~, ADR-0057; ~~`conv/`~~, ADR-0058)

`v4/` was a one-shot clean-room re-derivation of the v0.3 abstraction set
(one commit, zero activity after 2026-08-31, never a CI payload, never a
build input) — the three-question verdict (ADR? CI payload? differential
baseline?) came back all-no, and it retired out of the tree per this
repository's standing discipline. The verdicts and ADRs are on file;
the files live in git history (e993588 for v4, 2ccdc65 for conv).

### 5. Scaffolding layer

`docs/` (107 files: concepts, decisions — 50+ ADRs across their
lifecycle states, how-to, reference, tutorials; ADR-0009's
"five-stage five-class evolution history" is the corpus-wide
methodological core); `scripts/` (the check_* quality gates, invoked by
CI); `instruments/intentflow/observations/` (raw research measurements,
append-only).

## Why the repository looks like this (entry and exit rules)

1. **Entry**: every new paradigm stratum arrives with an ADR + a
   differential gate (slice→v5 did; conv/tape did: three legs each
   audited + a zero-intrusion promise to the kernel).
2. **Exit**: a stratum retires through an explicit ADR (e.g. ADR-0009's
   essence re-derivation disposition; ADR-0048 disposing of ADR-0009
   itself; ADR-0056 dissolving v6 into `src/`; ADR-0057 deleting v4;
   ADR-0058 retiring conv whole). **No layer has ever been silently
   deleted** — deletion would destroy differential baselines and audit
   evidence.
3. **The rule of thumb for "messy" directories**: ask three questions —
   does it have an ADR? is it a CI payload? is it a differential
   baseline? All three "no" (like `v4/`) is the only dead-layer verdict.
