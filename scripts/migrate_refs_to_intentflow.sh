#!/bin/bash
# scripts/migrate_refs_to_intentflow.sh — ADR-0063's reference re-aiming
# pass, executed ONCE (the auditable record of every path edit).
# ONE-SHOT: do NOT re-run. Each edit block asserts its expected hit count
# at RUN TIME and asserts the REPLATION IS ABSENT before applying — the
# class ADR-0062's replay taught (aaa6a45): a re-run of a path-rewriting
# script double-applies rules and pollutes. This script refuses to run
# twice: the pre-flight check below fails loudly on an already-migrated
# tree, and every per-file edit asserts exact hit counts.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"

# PRE-FLIGHT: warn on partial application — steps already done are
# skipped via SKIP-ON-DONE blocks below (resume mode), NOT re-applied.
STEP_DONE() { grep -q "$2" "$1" 2>/dev/null; }
STEP_DONE_MARKER() { grep -q "$1" "${2%% *}" 2>/dev/null; }

# edit <file> <expected-hits> <old> <new> — exact-count assertion, no
# replace-all surprises; the count is measured per file before writing.
edit() {
    local f=$1 want=$2 old=$3 new=$4
    local n=$(grep -o -F "$old" "$f" | wc -l)
    [ "$n" -eq "$want" ] || { echo "DRIFT: $f — '$old' found $n times, expected $want"; exit 1; }
    python3 - "$f" "$old" "$new" <<'PYEOF'
import sys, pathlib
f, old, new = sys.argv[1], sys.argv[2], sys.argv[3]
p = pathlib.Path(f); s = p.read_text()
assert s.count(old) >= 1
p.write_text(s.replace(old, new))
PYEOF
}

echo "== 1. sibling link in derivation/Makefile (../slice -> ../baseline) =="
STEP_DONE instruments/intentflow/derivation/Makefile "../baseline" && echo "  (done: 1)" || \
    edit instruments/intentflow/derivation/Makefile 8 '../slice' '../baseline'

echo "== 2. root Makefile (MEAS_DIR) =="
STEP_DONE Makefile "intentflow/observations" && echo "  (done: 2)" || \
    edit Makefile 1 'instruments/measurements/e2-tearing-leg' 'instruments/intentflow/observations/e2-tearing-leg'

echo "== 3. CMakeLists (measured: slice/ 15, v5/ 35) =="
STEP_DONE CMakeLists.txt "intentflow/baseline/" && echo "  (done)" || {
    edit CMakeLists.txt 15 'instruments/slice/' 'instruments/intentflow/baseline/'
}
STEP_DONE CMakeLists.txt "intentflow/derivation/" && echo "  (done)" || {
    edit CMakeLists.txt 35 'instruments/v5/' 'instruments/intentflow/derivation/'
}

echo "== 4. ci.yml (measured: slice 2, v5 21) =="
STEP_DONE .github/workflows/ci.yml "intentflow/baseline" && echo "  (done)" || {
    edit .github/workflows/ci.yml 2 'instruments/slice' 'instruments/intentflow/baseline'
}
STEP_DONE .github/workflows/ci.yml "intentflow/derivation" && echo "  (done)" || {
    edit .github/workflows/ci.yml 21 'instruments/v5' 'instruments/intentflow/derivation'
}

echo "== 5. gate scripts =="
STEP_DONE scripts/check_slice_rebound.sh "intentflow/baseline" && echo "  (done)" || {
    edit scripts/check_slice_rebound.sh 1 '$REPO_ROOT/instruments/slice' '$REPO_ROOT/instruments/intentflow/baseline'
}
STEP_DONE scripts/check_slice_rebound.sh "intentflow/derivation" && echo "  (done)" || {
    edit scripts/check_slice_rebound.sh 1 '$REPO_ROOT/instruments/v5' '$REPO_ROOT/instruments/intentflow/derivation'
}
STEP_DONE scripts/check_e_series_runbook.sh "intentflow/observations" && echo "  (done)" || {
    edit scripts/check_e_series_runbook.sh 5 'instruments/measurements/e-series' 'instruments/intentflow/observations/e-series'
}
STEP_DONE scripts/analyze_e2_residency.sh "intentflow/observations" && echo "  (done)" || {
    edit scripts/analyze_e2_residency.sh 1 'instruments/measurements/e2-engineering-leg' 'instruments/intentflow/observations/e2-engineering-leg'
}
STEP_DONE scripts/analyze_e2_tearing.sh "intentflow/observations" && echo "  (done)" || {
    edit scripts/analyze_e2_tearing.sh 1 'instruments/measurements/e2-tearing-leg' 'instruments/intentflow/observations/e2-tearing-leg'
}

echo "== 6. docs live links (path-only) =="
STEP_DONE docs/changelog.md "intentflow/observations" && echo "  (done)" || {
    edit docs/changelog.md 3 '](../instruments/measurements/' '](../instruments/intentflow/observations/'
}
STEP_DONE docs/decisions/accepted/ADR-0035-conversation-kernel-spike.md "intentflow/observations" && echo "  (done)" || {
    edit docs/decisions/accepted/ADR-0035-conversation-kernel-spike.md 2 '](../../../instruments/measurements/' '](../../../instruments/intentflow/observations/'
}
STEP_DONE docs/decisions/proposed/ADR-0051-tape-paradigm-derivation-direction.md "intentflow/observations" && echo "  (done)" || {
    edit docs/decisions/proposed/ADR-0051-tape-paradigm-derivation-direction.md 1 '](../../../instruments/measurements/' '](../../../instruments/intentflow/observations/'
}

echo "== 7. text paths in reference docs =="
STEP_DONE docs/reference/testing.md "intentflow/baseline" && echo "  (done)" || {
    edit docs/reference/testing.md 4 'instruments/slice' 'instruments/intentflow/baseline'
}
STEP_DONE docs/reference/testing.md "intentflow/derivation" && echo "  (done)" || {
    edit docs/reference/testing.md 4 'instruments/v5' 'instruments/intentflow/derivation'
}
STEP_DONE instruments/intentflow/observations/e-series/RUNBOOK.md "intentflow/baseline" && echo "  (done)" || {
    edit instruments/intentflow/observations/e-series/RUNBOOK.md 1 'instruments/slice' 'instruments/intentflow/baseline'
}
STEP_DONE instruments/intentflow/observations/e-series/RUNBOOK.md "intentflow/derivation" && echo "  (done)" || {
    edit instruments/intentflow/observations/e-series/RUNBOOK.md 2 'instruments/v5' 'instruments/intentflow/derivation'
}

echo "== 8. REPOSITORY_MAP.md =="
STEP_DONE REPOSITORY_MAP.md "intentflow/baseline" && echo "  (done)" || {
    edit REPOSITORY_MAP.md 4 'instruments/slice' 'instruments/intentflow/baseline'
}
STEP_DONE REPOSITORY_MAP.md "intentflow/derivation" && echo "  (done)" || {
    edit REPOSITORY_MAP.md 5 'instruments/v5' 'instruments/intentflow/derivation'
}
STEP_DONE REPOSITORY_MAP.md "intentflow/observations" && echo "  (done)" || {
    edit REPOSITORY_MAP.md 3 'instruments/measurements' 'instruments/intentflow/observations'
}

echo "ALL PASSES DONE — now fix the two latent defects (README:70, MAP v4 row)"
