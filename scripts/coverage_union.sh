#!/bin/sh
# scripts/coverage_union.sh — the coverage UNION (ADR-0121): run every
# stdout asset against the --coverage build (make coverage-union) and
# report what the kernel's lines have never executed.
#
# The union is deterministic by construction — the battery, the
# campaign with a FIXED seed and budget, the four stdout demos, the
# fault battery (ADR-0122; its runs are the same loop every time) — so the
# per-file never-executed counts are reproducible and the ratchet
# (check_coverage_floor.sh) can compare them. The budget is the same
# 20,000-iteration campaign the nightly runs; the demos are the ones
# `make check-examples` pins.
#
# Usage: scripts/coverage_union.sh [--table|--counts|--list] [cov-dir]
#   --table  per-file never-executed counts (default)
#   --counts machine form: "<src path> <count>" per kernel source
#   --list   every never-executed line: "<path>:<line>: <source text>"
# Exit: 0 always (reporting). Assumes make coverage-union has built
# build-cov/ (the gate calls it first).
set -eu
MODE="${1:---table}"
COV="${2:-build-cov}"
SEED="${COV_SEED:-12648430}"
ITERS="${COV_ITERS:-20000}"

cd "$(git rev-parse --show-toplevel 2>/dev/null || pwd)"

# run the assets from the coverage directory (their .gcda land there)
(
    cd "$COV" || exit 1
    rm -f ./*.gcda ./*.gcov
    ./test_world >/dev/null
    ./fuzz_world "$SEED" "$ITERS" >/dev/null 2>&1 </dev/null
    ./fault_world >/dev/null 2>&1 </dev/null
    for ex in world_counter world_pixels world_session board; do
        "./$ex" >/dev/null 2>&1 </dev/null
    done
)

# annotate from the repo root so gcov finds the sources
rm -f ./*.gcov
gcov -b -o "$COV/world" "$COV"/world/*.gcda >/dev/null 2>&1

# the union's record: every kernel source gcov annotated
SRCS=$(for g in *.gcov; do sed -n 's/^ *-: *0:Source://p' "$g"; done | sort)

case "$MODE" in
--table)
    total=0; uncovered=0
    echo "=== coverage union of src/world: battery + campaign ($ITERS iters, seed $SEED) + the stdout demos + the fault battery ==="
    for src in $SRCS; do
        g=$(grep -l "Source:$src\$" ./*.gcov | head -1)
        n=$(grep -cE '^ *#####:|^ *=====:' "$g" || true)
        lines=$(grep -vE '^ *-:' "$g" | grep -cE '^ *[0-9#=]+' || true)
        printf '%-28s never executed: %4d of %s instrumented lines\n' "$src" "$n" "$lines"
        total=$((total + lines)); uncovered=$((uncovered + n))
    done
    echo "total: $uncovered never-executed of $total instrumented lines"
    echo '(the ratchet: tests/coverage_floors.txt — make check-coverage; the ledger: docs/reference/testing.md)' 
    ;;
--counts)
    for src in $SRCS; do
        g=$(grep -l "Source:$src\$" ./*.gcov | head -1)
        printf '%s %s\n' "$src" "$(grep -cE '^ *#####:|^ *=====:' "$g" || true)"
    done
    ;;
--list)
    for src in $SRCS; do
        g=$(grep -l "Source:$src\$" ./*.gcov | head -1)
        grep -E '^ *#####:|^ *=====:' "$g" | sed -E "s|^ *([#=]+): *([0-9]+):(.*)\$|$src:\2:\3|"
    done
    ;;
*) echo "usage: $0 [--table|--counts|--list] [cov-dir]" >&2; exit 2 ;;
esac
rm -f ./*.gcov
exit 0
