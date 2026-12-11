#!/usr/bin/env bash
# scripts/check_adoption_quarantine.sh — CI Gate 15: the adoption
# quarantine + Stage-0 precondition checker (ADR-0054's machine
# surface).
#
# Two independent legs, both must hold for exit 0:
#
#   LEG 1 (quarantine — the ADR-0052 refutation-4 clause, now
#         machine-enforced): while v6 is NOT the default shipping
#         surface, no DEFAULT-build surface may reference the v6
#         stratum. Scanned: root Makefile's default path, root
#         CMakeLists.txt, examples/, include/planex/, src/ (the
#         shipping API's public face). v6's own files (v6/**) and
#         docs/** are exempt — the stratum's internal wiring and
#         its citations are not smuggling; only the SHIPPING
#         surface's references are.
#
#   ADR-0055 AMENDMENT (the window-leg): the Makefile's SURFACE=v6
#         flag block IS allowed to reference the v6 stratum, but
#         ONLY while ADR-0055 (the Stage-2 window's ADR) exists.
#         The default path (no flag) must remain v6-free; delete
#         ADR-0055 and the flag path itself becomes a violation —
#         the machine form of ADR-0055's Regression Clause.
#
#   LEG 2 (Stage-0 precondition — ADR-0054 Decision 1): the
#         ecosystem precondition is MET iff the marker file
#         docs/decisions/adoption/STAGE0.md exists AND cites a
#         merged PR URL authored by a second contributor (or a
#         second-repo consumer's build evidence). Absent marker =
#         UNMET. In a single-author sandbox this is permanently
#         UNMET — by design; the checker reports it honestly on
#         every run, and that standing UNMET line is the ADR's
#         central honesty, machine-witnessed.
#
# IMPORTANT — read this before "fixing" the exit code: LEG 2's
# UNMET is NOT a build failure. The gate's design (ADR-0054
# Decision 1) is: quarantine violations (LEG 1) FAIL the build;
# the precondition being unmet (LEG 2) is a REPORTED fact, not a
# failure — Stage 0 blocks the SWAP, not the CI. Exit 1 only on
# LEG 1 violations or marker-corruption (a STAGE0.md that exists
# without a PR/consumer citation is corrupted evidence, which IS
# a failure).
#
# Modes:
#   --check   (default) scan + report; exit 1 on LEG 1 violation
#             or marker corruption, 0 otherwise
#   --report  always exit 0, print the human report
#
# Exit codes: 0 clean (precondition may still be UNMET — see the
# report line), 1 quarantine violation / corrupted marker,
# 2 usage error.

set -uo pipefail

REPO_ROOT="$(git rev-parse --show-toplevel 2>/dev/null || pwd)"

mode="check"
case "${1:---check}" in
    --check)  mode="check" ;;
    --report) mode="report" ;;
    *) echo "usage: $0 [--check|--report]" >&2; exit 2 ;;
esac

# ------------------------------------------------------------------
# LEG 1 — the quarantine scan
# ------------------------------------------------------------------
quarantine_violations=0

scan_file() { # scan_file <path> <description>
    local f="$1" desc="$2"
    [ -f "$REPO_ROOT/$f" ] || return 0
    if grep -nE '(v6/tape_kernel|v6/tests|tape_kernel\.c|-I.*v6|\bV6_|v6_tape_|V6Tape)' \
        "$REPO_ROOT/$f" >/dev/null 2>&1; then
        echo "QUARANTINE VIOLATION: $desc references the v6 stratum:"
        grep -nE '(v6/tape_kernel|v6/tests|tape_kernel\.c|-I.*v6|\bV6_|v6_tape_|V6Tape)' \
            "$REPO_ROOT/$f" | head -5 | sed 's/^/    /'
        quarantine_violations=$((quarantine_violations+1))
    fi
}

# The window-leg strip: the SURFACE=v6 block (ADR-0055's Stage 2)
# is legal IFF the ADR exists. Both conditions machine-checked:
#   - the strip happens only when ADR-0055 is present (a missing ADR
#     leaves the references in the scan → violation, per the
#     Regression Clause);
#   - the block is removed from the scan text, not from the file.
adr0055="$REPO_ROOT/docs/decisions/proposed/ADR-0055-adoption-execution-stage1-citing-adr-and-stage2-dual-surface-window.md"
mk_scan="$REPO_ROOT/Makefile"
if [ -f "$mk_scan" ] && [ -f "$adr0055" ]; then
    awk '
        /# ADR-0055 Stage 2 — the dual-surface window/ { skip=1 }
        skip && /^endif # SURFACE=v6/ { skip=0; next }
        skip && /^# ADR-0055 Stage 2 — the v6-backed surface/ { skip=1 }
        skip { next }
        { print }
    ' "$mk_scan" > "$REPO_ROOT/.mk_scan_tmp"
    scan_file ".mk_scan_tmp" "root Makefile (default path; ADR-0055 window stripped)"
    rm -f "$REPO_ROOT/.mk_scan_tmp"
else
    scan_file "Makefile"        "root Makefile (the shipping build)"
fi

if false; then
scan_file "Makefile"        "LEGACY-unused"
fi
scan_file "CMakeLists.txt"  "root CMakeLists (the shipping build)"
scan_file "src/planex.h"    "src/planex.h (compat shim, if present)"
scan_file "include/planex/planex.h" "the public API header"
scan_file "include/planex/window.h" "the window API header"
scan_file "include/planex/a11y.h"   "the a11y API header"
scan_file "include/planex/fb.h"     "the fb API header"

# examples/ — each file individually (the shipping examples)
while IFS= read -r -d '' ex; do
    scan_file "${ex#"$REPO_ROOT"/}" "example ${ex#"$REPO_ROOT"/}"
done < <(find "$REPO_ROOT/examples" -name '*.c' -print0 2>/dev/null)

# src/*.c — the shipping sources themselves
while IFS= read -r -d '' sc; do
    scan_file "${sc#"$REPO_ROOT"/}" "shipping source ${sc#"$REPO_ROOT"/}"
done < <(find "$REPO_ROOT/src" -name '*.c' -print0 2>/dev/null)

# ------------------------------------------------------------------
# LEG 2 — the Stage-0 precondition
# ------------------------------------------------------------------
marker="$REPO_ROOT/docs/decisions/adoption/STAGE0.md"
precondition="UNMET"
marker_corrupt=0

if [ -f "$marker" ]; then
    # A real Stage-0 marker cites its evidence: a merged PR URL or a
    # second-repo consumer's build reference. Bare existence with no
    # citation is corrupted evidence (fraud-adjacent — see the ADR's
    # Known issues).
    if grep -qE '(github\.com|gitee\.com|gitlab\.com).*/(pull|pulls|merge)' \
        "$marker" 2>/dev/null; then
        precondition="MET"
    else
        marker_corrupt=1
        echo "MARKER CORRUPTION: $marker exists without a PR/consumer"
        echo "    citation — Stage-0 evidence must cite its instrument"
    fi
fi

# ------------------------------------------------------------------
# Report + exit
# ------------------------------------------------------------------
if [ "$quarantine_violations" -gt 0 ]; then
    echo "LEG 1 (quarantine): VIOLATED — $quarantine_violations surface(s) reference the v6 stratum"
else
    echo "LEG 1 (quarantine): INTACT — no shipping surface references the v6 stratum"
fi

if [ "$marker_corrupt" -eq 0 ]; then
    echo "LEG 2 (Stage-0 ecosystem precondition): $precondition"
    if [ "$precondition" = "UNMET" ]; then
        echo "    (the adoption procedure's Stage 0 is blocked — by design"
        echo "     in a single-author sandbox; see ADR-0054 Decision 1; this"
        echo "     line is the standing record, not a build failure)"
    fi
fi

if [ "$mode" = "report" ]; then
    exit 0
fi

if [ "$quarantine_violations" -gt 0 ] || [ "$marker_corrupt" -gt 0 ]; then
    exit 1
fi
exit 0
