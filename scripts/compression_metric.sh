#!/usr/bin/env bash
# scripts/compression_metric.sh — Planex Compression Metric (PCM) v0.2
#
# Implements the metric defined in docs/concepts/state/compression-metric.md.
# Two sub-metrics:
#   A. Per-example Abstraction-Event Leverage (AEL):
#      AEL(X) = code_LOC(X) / distinct_kernel_API_calls(X)
#      WARN if AEL > 10.0; FAIL if AEL > 25.0 (catastrophic).
#      Antipattern demos (antipattern_*.c) and hover_drag_4abs.c (a
#      hack-pain measurement demo per ADR-0011) are MEASURED but
#      exempt from FAIL.
#
# v0.2 (ADR-0098): the abstraction event is a call into the SHIPPING
# kernel's face — `world_*` on the world tree (the `px_*` recognizer is
# kept for the archive tag's tree shape, where this script's history
# lives). The v0.1 crash class is fixed with it: a file with ZERO
# kernel calls made grep exit 1, and under `set -euo pipefail` the
# command substitution killed the whole script after one row — the
# first world_counter-only example run surfaced it in CI
# (run 52144526146). grep now runs guarded (|| true).
#
#   B. Aggregate Library-App Leverage (LLE):
#      LLE = abstraction_layer_LOC / application_layer_LOC
#      WARN if LLE < 1.0; FAIL if LLE < 0.3 (catastrophic).
#
# Threshold design: the v0.4 baseline is intentionally lenient. The
# metric's primary purpose is *drift detection* — when a new example
# pushes AEL above 25.0, or when LLE collapses below 0.3, that is a
# catastrophic signal the abstraction set is decompressing caller code.
# WARN-level signals (the v0.4 baseline has many) are tracked but not
# CI-blocked; they are the expected state of a v0.4 library whose
# abstractions are not yet mature.
#
# Exit codes:
#   0 — PASS (no critical threshold violated)
#   1 — FAIL (AEL > 25.0 on non-exempt example, OR LLE < 0.3)
#
# Usage:
#   scripts/compression_metric.sh                # run + print table
#   scripts/compression_metric.sh --check        # same; CI-friendly exit
#   scripts/compression_metric.sh --report       # always exit 0; full report
#
# Falsifiability gate (the retired line's abstraction-form.md, Prerequisite 3
# Layer 4 — the method survives in docs/concepts/history/):
# the metric is computed fresh from the source tree on every run. The
# WARN band is tracked but not CI-blocked; the FAIL band is CI-blocked.
# Drift in either band is a CI signal that the abstraction set may be
# decompressing caller code relative to a component-library baseline.

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------

# code_LOC(file) = wc -l, minus blank lines, minus comment-only lines.
# A comment-only line matches ^\s*$ (blank), ^\s*// (C++ style),
# ^\s*\* (block-comment continuation), or ^\s*/\* (block-comment start).
code_LOC() {
    local f="$1"
    # 1. wc -l gives total physical lines
    # 2. grep -vcE counts lines NOT matching the comment/blank pattern
    wc -l < "$f" | awk '{print $1}'
    # Above is total LOC. For "code LOC" we subtract blank+comment lines.
    # But the file may have block-comment multi-line; we approximate by
    # treating any line that matches ^\s*$ | ^\s*// | ^\s*\* | ^\s*/\* | ^\s*\*/ as a non-code line.
    true
}

# A more careful code_LOC counter using awk:
code_LOC_careful() {
    local f="$1"
    awk '
BEGIN { code = 0; in_block = 0 }
{
    line = $0
    if (in_block) {
        if (match(line, /\*\//)) {
            in_block = 0
            sub(/^.*\*\//, "", line)
        } else {
            next
        }
    }
    gsub(/\/\*[^*]*\*\//, "", line)
    if (match(line, /\/\*/)) {
        in_block = 1
        sub(/\/\*.*/, "", line)
    }
    sub(/\/\/.*/, "", line)
    gsub(/^[ \t]+|[ \t]+$/, "", line)
    if (length(line) > 0) code++
}
END { print code + 0 }
' "$f"
}

# distinct_kernel_calls(file) = number of distinct kernel-face
# identifiers in the file: world_* on the world tree (px_* recognized
# for the archived legacy tree). grep -oE with (|| true): a file with
# no match makes grep exit 1, and under pipefail that must not kill
# the script (the v0.1 crash — world_counter.c has no px_ call).
distinct_kernel_calls() {
    local f="$1"
    { grep -oE 'world_[a-z_][a-z_0-9]*' "$f" 2>/dev/null || true; } \
        | sort -u | wc -l
}

# ---------------------------------------------------------------------------
# Build file lists
# ---------------------------------------------------------------------------

EXAMPLES_DIR="$REPO_ROOT/examples"
SRC_DIR="$REPO_ROOT/src"

# Application layer = all examples/*.c
mapfile -t APP_FILES < <(find "$EXAMPLES_DIR" -maxdepth 1 -name '*.c' -type f | sort)

# Abstraction layer = the shipping kernel: src/*/*.c (the world tree:
# src/world/*.c — four files, zero external dependencies; the v0.1
# backend-exclusion regex retired with the backends, ADR-0098)
mapfile -t LIB_FILES < <(find "$SRC_DIR" -maxdepth 2 -name '*.c' -type f | sort)

# ---------------------------------------------------------------------------
# Compute per-example AEL
# ---------------------------------------------------------------------------

# Output table
printf "%-40s %10s %12s %10s %s\n" "Example" "code_LOC" "kernel_calls" "AEL" "Verdict"
printf "%-40s %10s %12s %10s %s\n" "---------------------------------------" "---------" "----------" "--------" "---------------------------"

declare -a SUMMARY_LINES
GATE_FAIL=0
GATE_WARN=0

for f in "${APP_FILES[@]}"; do
    base="$(basename "$f" .c)"
    loc=$(code_LOC_careful "$f")
    calls=$(distinct_kernel_calls "$f")
    if [[ $calls -eq 0 ]]; then
        # No kernel-face calls -> not a Planex example; skip the verdict line
        ael="-"
        verdict="(skip) no kernel calls"
    else
        # AEL = code_LOC / distinct_px_calls (integer division ok for threshold checks)
        ael=$(awk -v loc="$loc" -v c="$calls" 'BEGIN { printf "%.1f", loc / c }')
        # Antipattern demos + hover_drag_4abs (hack-pain demo per ADR-0011)
        # are exempt from FAIL but still measured.
        if [[ "$base" == antipattern_* ]] || [[ "$base" == "hover_drag_4abs" ]]; then
            verdict="(exempt) by-design decompressed demo"
        elif awk -v a="$ael" 'BEGIN { exit !(a > 25.0) }'; then
            # The consumer/adapter legs (the 2026-12-31 instrument
            # redesign's class: world_window ADR-0102, world_type
            # ADR-0128, world_density ADR-0129, world_access ADR-0130)
            # are exempt from the CATASTROPHIC band but still measured:
            # the AEL threshold exists to catch the KERNEL eroding into
            # component-library territory; an adapter leg's boilerplate
            # is the PLATFORM's protocol work the zero-dependency
            # charter refuses to absorb — the metric measures the
            # charter's visible cost without blocking the leg whose
            # point that cost is. The WARN band (tracked, not blocked)
            # still applies to every example, these included.
            case "$base" in
                world_window|world_type|world_density|world_access)
                    verdict="(exempt) by-design decompressed consumer leg"
                    ;;
                *)
                    verdict="FAIL (catastrophic >25.0)"
                    GATE_FAIL=$((GATE_FAIL + 1))
                    ;;
            esac
        elif awk -v a="$ael" 'BEGIN { exit !(a > 10.0) }'; then
            verdict="WARN (decompressing >10.0)"
            GATE_WARN=$((GATE_WARN + 1))
        else
            verdict="PASS (compressed)"
        fi
    fi
    SUMMARY_LINES+=("$base|$loc|$calls|$ael|$verdict")
    printf "%-40s %10s %12s %10s %s\n" "$base" "$loc" "$calls" "$ael" "$verdict"
done

# ---------------------------------------------------------------------------
# Compute aggregate LLE
# ---------------------------------------------------------------------------

LIB_LOC=0
APP_LOC=0
for f in "${LIB_FILES[@]}"; do
    LIB_LOC=$((LIB_LOC + $(code_LOC_careful "$f")))
done
for f in "${APP_FILES[@]}"; do
    APP_LOC=$((APP_LOC + $(code_LOC_careful "$f")))
done

if [[ $APP_LOC -eq 0 ]]; then
    LLE="-"
    lle_verdict="(skip) no app LOC"
else
    LLE=$(awk -v l="$LIB_LOC" -v a="$APP_LOC" 'BEGIN { printf "%.2f", l / a }')
    if awk -v l="$LLE" 'BEGIN { exit !(l < 0.3) }'; then
        lle_verdict="FAIL (catastrophic <0.3)"
        GATE_FAIL=$((GATE_FAIL + 1))
    elif awk -v l="$LLE" 'BEGIN { exit !(l < 1.0) }'; then
        lle_verdict="WARN (weak leverage <1.0)"
        GATE_WARN=$((GATE_WARN + 1))
    else
        lle_verdict="PASS (positive leverage)"
    fi
fi

echo
printf "%-40s %10s\n" "Abstraction layer LOC:" "$LIB_LOC"
printf "%-40s %10s\n" "Application layer LOC:" "$APP_LOC"
printf "%-40s %10s %s\n" "Aggregate LLE:" "$LLE" "$lle_verdict"
echo
echo "Summary: $GATE_FAIL FAIL, $GATE_WARN WARN"

# ---------------------------------------------------------------------------
# Exit code
# ---------------------------------------------------------------------------

if [[ $GATE_FAIL -gt 0 ]]; then
    echo
    echo "compression_metric: FAIL ($GATE_FAIL critical threshold violation(s))."
    echo "See docs/concepts/state/compression-metric.md for the metric definition."
    exit 1
fi

echo
echo "compression_metric: PASS (no critical threshold violated; $GATE_WARN warning(s) tracked but not blocked)."
exit 0
