#!/bin/bash
# scripts/migrate_refs_to_instruments.sh — ADR-0062's reference re-aiming
# pass, executed ONCE (kept as the auditable record of every path edit).
# ONE-SHOT record (ADR-0062): do NOT re-run on a migrated tree — the
# ../src→../../src rule family would match the already-migrated
# ../../src a second time (the self-pollution the first replay hit).
# Every edit is path-only; the executed diff is preserved in git.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"

# path rewrite helper: applies ordered rules, fails loudly if a rule
# matches zero times when count>0 is expected (drift detection).
edit() { # file expect_min rules...
    local f=$1 min=$2; shift 2
    local before=$(sha256sum "$f" | cut -d' ' -f1)
    python3 - "$f" "$min" "$@" <<'PYEOF'
import sys, pathlib
f, min_ = sys.argv[1], int(sys.argv[2])
rules = sys.argv[3:]
p = pathlib.Path(f); s = p.read_text()
hits = 0
for r in rules:
    old, new = r.split('\t', 1)
    hits += s.count(old)
    s = s.replace(old, new)
p.write_text(s)
assert hits >= min_, f"DRIFT: {f}: only {hits} hits, expected >= {min_}"
PYEOF
    local after=$(sha256sum "$f" | cut -d' ' -f1)
    [ "$before" != "$after" ] || echo "  (no-change: $f)"
}

echo "== 1. root Makefile (MEAS_DIR) =="
edit Makefile 1 \
    $'measurements/e2-tearing-leg\tinstruments/measurements/e2-tearing-leg'

echo "== 2. CMakeLists.txt (slice/ v5/ paths, guard against double prefix) =="
edit CMakeLists.txt 40 \
    $'instruments/slice/\tinstruments/slice/' \
    $'instruments/v5/\tinstruments/v5/' \
    $'slice/src/\tinstruments/slice/src/' \
    $'slice/include/\tinstruments/slice/include/' \
    $'slice/app/\tinstruments/slice/app/' \
    $'slice/tests/\tinstruments/slice/tests/' \
    $'v5/src/\tinstruments/v5/src/' \
    $'v5/include/\tinstruments/v5/include/' \
    $'v5/tests/\tinstruments/v5/tests/' \
    $'v5/client/\tinstruments/v5/client/'

echo "== 3. ci.yml =="
edit .github/workflows/ci.yml 20 \
    $'instruments/slice/\tinstruments/slice/' \
    $'instruments/v5/\tinstruments/v5/' \
    $'-C slice \t-C instruments/slice ' \
    $'-C v5 \t-C instruments/v5 ' \
    $'-C v5/client\t-C instruments/v5/client' \
    $'v5/client/tests/golden/\tinstruments/v5/client/tests/golden/' \
    $'slice/\tinstruments/slice/' \
    $'v5/\tinstruments/v5/' \
    $'measurements/\tinstruments/measurements/'

echo "== 4. gate scripts (REPO_ROOT-anchored constants + usage docs) =="
edit scripts/check_e_series_runbook.sh 4 \
    $'measurements/e-series\tinstruments/measurements/e-series'
edit scripts/analyze_e2_residency.sh 1 \
    $'measurements/e2-engineering-leg\tinstruments/measurements/e2-engineering-leg'
edit scripts/analyze_e2_tearing.sh 1 \
    $'measurements/e2-tearing-leg\tinstruments/measurements/e2-tearing-leg'
edit scripts/check_slice_rebound.sh 2 \
    $'$REPO_ROOT/slice\t$REPO_ROOT/instruments/slice' \
    $'$REPO_ROOT/v5\t$REPO_ROOT/instruments/v5'

echo "== 5. internal Makefiles (parent-crossing relative paths ONLY; v5<->slice sibling links stay) =="
edit instruments/slice/Makefile 6 \
    $'../src/\t../../src/' \
    $'../include\t../../include' \
    $'../scripts/\t../../scripts/'
edit instruments/v5/Makefile 1 \
    $'../scripts/\t../../scripts/'

echo "== 6. docs live markdown links (path-only) =="
edit docs/changelog.md 3 \
    $'](../measurements/\t](../../instruments/measurements/'
edit docs/decisions/accepted/ADR-0035-conversation-kernel-spike.md 2 \
    $'](../../../measurements/\t](../../../../instruments/measurements/'
edit docs/decisions/proposed/ADR-0051-tape-paradigm-derivation-direction.md 1 \
    $'](../../../measurements/\t](../../../../instruments/measurements/'

echo "== 7. testing.md / RUNBOOK text paths =="
edit docs/reference/testing.md 6 \
    $'`slice/`\t`instruments/slice/`' \
    $'`v5/`\t`instruments/v5/`' \
    $'`measurements/`\t`instruments/measurements/`' \
    $'slice/\tinstruments/slice/' \
    $'v5/\tinstruments/v5/' \
    $'measurements/\tinstruments/measurements/'
edit instruments/measurements/e-series/RUNBOOK.md 2 \
    $'slice/\tinstruments/slice/' \
    $'v5/\tinstruments/v5/'

echo "== 8. REPOSITORY_MAP.md directory table =="
edit REPOSITORY_MAP.md 8 \
    $'`measurements/`\t`instruments/measurements/`' \
    $'`slice/`\t`instruments/slice/`' \
    $'`v5/`\t`instruments/v5/`' \
    $'measurements/\tinstruments/measurements/' \
    $'slice/\tinstruments/slice/' \
    $'v5/\tinstruments/v5/'

echo "ALL PASSES DONE"
