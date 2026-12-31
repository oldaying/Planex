#!/usr/bin/env bash
# scripts/check_adoption_quarantine.sh — CI Gate 15: the retirement
# post-state checker, inverted by ADR-0098.
#
# Two independent legs, both must hold for exit 0:
#
#   LEG 1 (retirement state — ADR-0098's clauses, machine-enforced;
#         the ADR-0056 form this gate carried before v0.11 REQUIRED
#         the band kernel's presence — the exact inverse, because it
#         was that era's retirement state): the legacy-line removal
#         is IRREVERSIBLE in tree shape — the retired files must NOT
#         exist (include/planex/tape_kernel.h, include/planex/planex.h,
#         the src/act|meaning|present plane tree, the classic arm),
#         no root-build/public surface may reference the dissolved
#         paths, and the shipping include face is world.h alone. A
#         reappearing file or a smuggled reference fails the build —
#         the machine form of ADR-0098's Regression Clause. The
#         archive tag legacy-band-kernel-2026-12-28 is the only
#         sanctioned resurrection path.
#
#   LEG 2 (Stage-0 precondition — ADR-0054 Decision 1): unchanged.
#         The ecosystem precondition is MET iff the marker file
#         docs/decisions/adoption/STAGE0.md exists AND cites a
#         merged PR URL authored by a second contributor (or a
#         second-repo consumer's build evidence). Absent marker =
#         UNMET. In a single-author repository this is permanently
#         UNMET — by design; the checker reports it honestly on
#         every run, and that standing UNMET line is the ADR's
#         central honesty, machine-witnessed (and since ADR-0098 it
#         is also the no-consumers evidence that made the compressed
#         whole-face removal honest: a window system protects
#         consumers, and there are none).
#
# IMPORTANT — read this before "fixing" the exit code: LEG 2's
# UNMET is NOT a build failure. The gate's design (ADR-0054
# Decision 1) is: quarantine violations (LEG 1) FAIL the build;
# the precondition being unmet (LEG 2) is a REPORTED fact, not a
# failure — Stage 0 blocks the SWAP, not the CI. Exit 1 only on
# LEG 1 violations or marker-corruption (a STAGE0.md that exists
# without a PR/consumer citation is corrupted evidence, which IS a
# failure).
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
# LEG 1 — the retirement-state assertions (ADR-0098; the ADR-0056
#         form this gate carried through v0.10 enforced the band
#         kernel's PRESENCE — the inverse state, kept in history)
# ------------------------------------------------------------------
quarantine_violations=0

# 1a) The dissolved strata must NOT exist (v6/ from ADR-0056's era;
#     kept — a resurrected stratum directory is the smuggle shape).
if [ -d "$REPO_ROOT/v6" ]; then
    echo "RETIREMENT VIOLATION: the v6/ stratum directory still exists —"
    echo "    ADR-0056 dissolved it; ADR-0098 dissolved its successor too."
    quarantine_violations=$((quarantine_violations+1))
fi

# 1b) The retired legacy-line files must NOT exist (ADR-0098): the
#     band kernel, its public face, and the classic arm.
for f in include/planex/tape_kernel.h include/planex/planex.h \
         instruments/intentflow/baseline/app/classic_arm.c; do
    if [ -f "$REPO_ROOT/$f" ]; then
        echo "RETIREMENT VIOLATION: $f exists — ADR-0098 removed the whole"
        echo "    legacy line; the archive tag legacy-band-kernel-2026-12-28"
        echo "    is the sanctioned resurrection path, not the tree."
        quarantine_violations=$((quarantine_violations+1))
    fi
done

# 1c) The plane directories that served the retired face must NOT
#     exist; the shipping include face is world.h alone.
for d in src/act src/meaning src/present; do
    if [ -d "$REPO_ROOT/$d" ]; then
        echo "RETIREMENT VIOLATION: the $d/ plane directory exists — ADR-0098"
        echo "    removed the plane tree with the face it served."
        quarantine_violations=$((quarantine_violations+1))
    fi
done
for h in "$REPO_ROOT"/include/planex/*.h; do
    bn=$(basename "$h")
    if [ "$bn" != "world.h" ]; then
        echo "RETIREMENT VIOLATION: include/planex/$bn — the shipping face is"
        echo "    world.h alone (ADR-0097/0098); a second public kernel header"
        echo "    needs a superseding ADR before it exists."
        quarantine_violations=$((quarantine_violations+1))
    fi
done

# 1d) No root-build or public surface may reference the dissolved
#     legacy paths (the old v6 patterns kept; the plane paths and
#     the retired headers added — a build line that reaches into a
#     deleted tree is a smuggled dependency).
scan_file() { # scan_file <path> <description>
    local f="$1" desc="$2"
    [ -f "$REPO_ROOT/$f" ] || return 0
    if grep -nE '(v6/src|v6/include|v6/tests|-I.*v6|make -C v6|src/act/|src/meaning/|src/present/|planex/planex\.h|planex/tape_kernel\.h)' \
        "$REPO_ROOT/$f" >/dev/null 2>&1; then
        echo "RETIREMENT VIOLATION: $desc references a dissolved legacy path:"
        grep -nE '(v6/src|v6/include|v6/tests|-I.*v6|make -C v6|src/act/|src/meaning/|src/present/|planex/planex\.h|planex/tape_kernel\.h)' \
            "$REPO_ROOT/$f" | head -5 | sed 's/^/    /'
        quarantine_violations=$((quarantine_violations+1))
    fi
}

scan_file "Makefile"        "root Makefile (the shipping build)"
scan_file "CMakeLists.txt"  "root CMakeLists (the shipping build)"
scan_file "include/planex/world.h" "the public API header"

# examples/ — each file individually (the shipping examples)
while IFS= read -r -d '' ex; do
    scan_file "${ex#"$REPO_ROOT"/}" "example ${ex#"$REPO_ROOT"/}"
done < <(find "$REPO_ROOT/examples" -name '*.c' -print0 2>/dev/null)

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
    echo "LEG 1 (quarantine): VIOLATED — $quarantine_violations surface(s) resurrect or reference the retired legacy line"
else
    echo "LEG 1 (quarantine): INTACT — the legacy line stays retired (ADR-0098); no shipping surface resurrects it"
fi

if [ "$marker_corrupt" -eq 0 ]; then
    echo "LEG 2 (Stage-0 ecosystem precondition): $precondition"
    if [ "$precondition" = "UNMET" ]; then
        echo "    (the adoption procedure's Stage 0 is blocked — by design"
        echo "     in a single-author repository; see ADR-0054 Decision 1; this"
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
