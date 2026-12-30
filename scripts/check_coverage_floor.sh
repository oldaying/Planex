#!/bin/sh
# scripts/check_coverage_floor.sh — the coverage ratchet (ADR-0121).
#
# What the gate is: an ACCOUNTING rule, not a quota. Every line of the
# kernel the union (battery + campaign + stdout demos) never executes is
# either covered by a test or counted against a floor in
# tests/coverage_floors.txt — and the floors only turn DOWN.
#
#   a file's never-executed count EXCEEDS its floor  -> RED: new
#     unexercised lines; cover them (a law, a campaign draw) or raise
#     the floor by hand in the same commit, with the reason recorded in
#     the ledger (docs/reference/testing.md, "The coverage ledger").
#   a file's count drops BELOW its floor -> RED: the floor is stale,
#     lower it (scripts/check_coverage_floor.sh --update).
#   a kernel source with no floor line -> RED: register it.
#
# Why not a percentage quota: coverage measures that a line ran, not
# what its run established (Google's testing book; ADR-0061's N8). The
# ratchet keeps the UNEXERCISED SET visible and shrinking without ever
# paying for tests that only move a number.
#
# Usage: scripts/check_coverage_floor.sh [--check|--update]
#   --check  build the union, compare with the floors (default)
#   --update rewrite the floors from a fresh measurement; refuses to
#            RAISE any floor (the ratchet turns one way)
# Exit: 0 green; 1 red; 2 measurement/build failure.
set -u
MODE="${1:---check}"
FLOORS="tests/coverage_floors.txt"
cd "$(git rev-parse --show-toplevel 2>/dev/null || pwd)" || exit 2

make -s coverage-union >/dev/null || { echo "coverage floor: FATAL — the union build failed"; exit 2; }
MEAS=$(mktemp) || exit 2
./scripts/coverage_union.sh --counts > "$MEAS" 2>/dev/null || { rm -f "$MEAS"; echo "coverage floor: FATAL — the union run failed"; exit 2; }

if [ "$MODE" = "--update" ]; then
    raised=0
    while read -r src n; do
        [ -n "$src" ] || continue
        old=$(awk -v s="$src" '$1 == s { print $2 }' "$FLOORS" 2>/dev/null)
        if [ -n "$old" ] && [ "$n" -gt "$old" ]; then
            echo "coverage floor: REFUSED — $src rose $old -> $n (cover the lines, or raise the floor by hand with a ledger reason)"; raised=1
        fi
    done < "$MEAS"
    [ "$raised" -eq 0 ] || { rm -f "$MEAS"; exit 1; }
    {
        echo "# tests/coverage_floors.txt — the coverage ratchet (ADR-0121)."
        echo "# <kernel source> <max never-executed lines>, measured by the union"
        echo "# (battery + campaign seed 12648430 x 20000 + the stdout demos) with"
        echo "# gcc 14's gcov; gate: make check-coverage; ledger: docs/reference/testing.md."
        echo "# The gate is RED when a count exceeds its floor (new unexercised"
        echo "# lines: cover them or raise the floor BY HAND with a ledger reason)"
        echo "# and when it drops below (stale: scripts/check_coverage_floor.sh --update)."
        cat "$MEAS"
    } > "$FLOORS.new"
    mv "$FLOORS.new" "$FLOORS"
    echo "coverage floor: floors set to the measurement ($(grep -c . "$FLOORS") kernel sources)"
    rm -f "$MEAS"
    exit 0
fi

red=0; nfiles=0
while read -r src n; do
    nfiles=$((nfiles + 1))
    [ -n "$src" ] || continue
    floor=$(awk -v s="$src" '$1 == s && $0 !~ /^#/ { print $2 }' "$FLOORS" 2>/dev/null)
    if [ -z "$floor" ]; then
        echo "coverage floor: RED — $src has no floor line in $FLOORS (register it)"; red=1; continue
    fi
    if [ "$n" -gt "$floor" ]; then
        echo "coverage floor: RED — $src never-executed $n > floor $floor (cover the new lines, or raise the floor by hand with a ledger reason)"; red=1
    elif [ "$n" -lt "$floor" ]; then
        echo "coverage floor: RED — $src never-executed $n < floor $floor (the floor is stale: scripts/check_coverage_floor.sh --update)"; red=1
    else
        printf 'coverage floor: %s at its floor (%s never-executed)\n' "$src" "$n"
    fi
done < "$MEAS"

# a floor line for a source that no longer exists is a stale claim
while read -r src rest; do
    case "$src" in \#*|"") continue ;; esac
    [ -f "$src" ] || { echo "coverage floor: RED — $FLOORS lists $src, which is not in the tree"; red=1; }
done < "$FLOORS"

[ "$red" -eq 0 ] || { rm -f "$MEAS"; echo "coverage floor: FAIL"; exit 1; }
rm -f "$MEAS"
echo "coverage floor: PASS ($nfiles kernel sources at or below their floors — the never-executed set only shrinks)"
exit 0
