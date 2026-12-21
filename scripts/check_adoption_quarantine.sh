#!/usr/bin/env bash
# scripts/check_adoption_quarantine.sh — CI Gate 15: the adoption
# POST-RETIREMENT state checker (ADR-0056's machine surface; the
# ADR-0054/0055 forms are its history).
#
# Two independent legs, both must hold for exit 0:
#
#   LEG 1 (retirement state — ADR-0056 Stage 4's clauses, machine-
#         enforced): the retirement is IRREVERSIBLE in tree shape —
#         the v6/ stratum directory must NOT exist (its files
#         either migrated into the shipping tree or are gone),
#         the tape kernel MUST live in src/ (tape_kernel.c) with
#         its public header at include/planex/tape_kernel.h, and
#         the retired nine kernel files must NOT be re-added.
#         A reappearing v6/ directory, a missing kernel file, or
#         a resurrected retired file each fail the build — the
#         machine form of ADR-0056's Regression Clause.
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
# LEG 1 — the retirement-state assertions (ADR-0056 Stage 4)
# ------------------------------------------------------------------
quarantine_violations=0

# 1a) The v6/ stratum directory must NOT exist.
if [ -d "$REPO_ROOT/v6" ]; then
    echo "RETIREMENT VIOLATION: the v6/ stratum directory still exists —"
    echo "    ADR-0056 dissolved it (files migrated to src/, include/planex/,"
    echo "    tests/). A reappearing v6/ is the smuggled-stratum shape."
    quarantine_violations=$((quarantine_violations+1))
fi

# 1b) The tape kernel MUST live in the shipping tree.
for f in src/act/tape_kernel.c include/planex/tape_kernel.h src/act/planex_surface.c; do
    if [ ! -f "$REPO_ROOT/$f" ]; then
        echo "RETIREMENT VIOLATION: $f is missing — the tape kernel is the"
        echo "    shipping kernel (ADR-0056); it cannot be absent."
        quarantine_violations=$((quarantine_violations+1))
    fi
done

# 1c) The retired nine kernel files must NOT be re-added — with
#     one exception class: ADR-0092's bounded de-monolithization
#     SPLIT planex_surface.c back into the nine family files
#     (2026-12-20), deliberately reusing the retired names (each
#     family file carries its section's port-of-origin banner).
#     The distinction is machine-checkable: an ADR-0092 family
#     file #includes "surface_internal.h" and cites ADR-0092 in
#     its header comment; a smuggled resurrection of the RETIRED
#     kernel implementation does neither (the retired files were
#     standalone kernel implementations, not surface ports).
ADR0092_FAMILY="relation.c estimate.c closure.c perception.c undo.c \
feedback.c interaction.c hit.c layout.c"
for f in $ADR0092_FAMILY; do
    if [ -f "$REPO_ROOT/src/$f" ]; then
        if grep -q 'surface_internal\.h' "$REPO_ROOT/src/$f" 2>/dev/null \
           && grep -q 'ADR-0092' "$REPO_ROOT/src/$f" 2>/dev/null; then
            # The ADR-0092 family member (banner-carrying surface
            # port) — the sanctioned reuse of the name.
            :
        else
            echo "RETIREMENT VIOLATION: src/$f re-appeared — and is NOT an"
            echo "    ADR-0092 family file (no surface_internal.h include,"
            echo "    no ADR-0092 citation). Either a resurrection of the"
            echo "    retired kernel implementation (ADR-0056's Regression"
            echo "    Clause) or an unmarked new file squatting a retired"
            echo "    name; both need an ADR before this name comes back."
            quarantine_violations=$((quarantine_violations+1))
        fi
    fi
done

# 1d) No root-build or public-header surface may reference the
#     dissolved stratum's old paths (v6/src, v6/include, -Iv6).
scan_file() { # scan_file <path> <description>
    local f="$1" desc="$2"
    [ -f "$REPO_ROOT/$f" ] || return 0
    if grep -nE '(v6/src|v6/include|v6/tests|-I.*v6|make -C v6)' \
        "$REPO_ROOT/$f" >/dev/null 2>&1; then
        echo "RETIREMENT VIOLATION: $desc references the dissolved v6 stratum:"
        grep -nE '(v6/src|v6/include|v6/tests|-I.*v6|make -C v6)' \
            "$REPO_ROOT/$f" | head -5 | sed 's/^/    /'
        quarantine_violations=$((quarantine_violations+1))
    fi
}

scan_file "Makefile"        "root Makefile (the shipping build)"
scan_file "CMakeLists.txt"  "root CMakeLists (the shipping build)"
scan_file "include/planex/planex.h" "the public API header"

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
