#!/bin/sh
# scripts/coverage_report.sh — ADR-0061 Phase 1: print the per-file
# line-coverage table from build-cov/*.gcda (the make coverage track).
# Robust pairing: gcov emits "File 'x'" then "Lines executed:..." —
# but headers can emit File lines WITHOUT a Lines line, so a fixed
# paste - - mis-pairs. This state machine pairs them correctly.
#
# Usage: scripts/coverage_report.sh [gcda-dir=build-cov]
# Exit: 0 always (reporting only; the measure-first stance has NO
# threshold — see docs/reference/testing.md).

set -eu
dir="${1:-build-cov}"
cd "$dir"

# find -name: the objects live in per-source subdirs (build-cov/world/
# since the plane-less world tree; build-cov/act|meaning|present/ in the
# archived tree) — a top-level *.gcda glob sees only the suite drivers
# and silently reports nothing for the library itself.
gcov -l $(find . -name '*.gcda') 2>/dev/null | awk '
    /^File / { f = $0
               sub(/^File ./, "", f); sub(/.$/, "", f) }
    /^Lines executed/ { if (f != "") { print f, $2, $3, $4; f = "" } }
' | sort -u | awk '{ printf "%-28s %-8s %s %s\n", $1, $2, $3, $4 }'
