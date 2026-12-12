#!/usr/bin/env bash
#
# analyze_e2_tearing.sh — recompute the E2 tearing leg's published
# numbers from the raw CSV (vol. 6 §2.4's recomputation rule: the
# published numbers must be recomputable by anyone, from the raw
# data alone, without re-running the instrument).
#
# Adjudicates ADR-0035 promotion criterion (a): "the shipping
# coherence hazard is MEASURED real in a corpus app (an aggregate
# channel tearing)". The registered reading of the current
# shipping engine:
#
#   C-Ta: the push arm (sequential writes, the corpus's natural
#         style) tears on EVERY first-of-pair write —
#         torn_firings == moves.
#   C-Tb: the pause arm (the documented manual discipline,
#         px_loop_pause/resume) tears IDENTICALLY — the v0.5
#         Phase 2 auto-invoke seam is outside the loop's gate —
#         AND the loop-bound channel renders exactly once per
#         move, coherently (the discipline's own reach, working
#         where it is wired).
#   C-Tc: the diamond sink recomputes exactly twice per move in
#         both arms (the multi-source glitch, counted).
#
# If any boundary fails: either the shipping engine gained a
# coherence mechanism (a turn landed in src/ — update this leg's
# adjudication and ADR-0035's criterion notes) or the instrument
# drifted. Either way the gate fails loudly rather than passing
# on a changed world.
#
# Usage: scripts/analyze_e2_tearing.sh instruments/intentflow/observations/e2-tearing-leg/e2_tearing.csv
set -eu

if [ $# -ne 1 ]; then
    echo "usage: $0 <e2_tearing.csv>" >&2
    exit 2
fi
CSV="$1"
if [ ! -f "$CSV" ]; then
    echo "no such file: $CSV" >&2
    exit 2
fi

# Extract the two data rows (comment lines start with '#').
row_for() {
    awk -F, -v arm="$1" '$1 == arm {print; exit}' "$CSV"
}
PUSH=$(row_for push)
PAUSE=$(row_for pause)

if [ -z "$PUSH" ] || [ -z "$PAUSE" ]; then
    echo "e2_tearing: FAIL — the CSV is missing an arm row (got push='${PUSH:-none}' pause='${PAUSE:-none}')" >&2
    exit 1
fi

fail=0

check() {
    # check <arm> <field-index> <expected-value> <label>
    arm="$1"; idx="$2"; want="$3"; label="$4"
    row="$5"
    got=$(echo "$row" | awk -F, -v i="$idx" '{print $i}')
    if [ "$got" != "$want" ]; then
        echo "e2_tearing: FAIL — $arm $label: got $got, expected $want"
        fail=1
    else
        echo "e2_tearing: $arm $label = $got (OK)"
    fi
}

pmoves=$(echo "$PUSH"  | awk -F, '{print $2}')
qmoves=$(echo "$PAUSE" | awk -F, '{print $2}')

echo "e2_tearing: adjudicating ADR-0035 criterion (a) from $CSV"
echo

# ---- structural integrity (the instrument's own checks, re-derived)
check push 3 $((pmoves * 2)) "channel firings == 2 x moves" "$PUSH"
check push 5 "$pmoves"       "coherent firings == moves"    "$PUSH"
check push 6 $((pmoves * 2)) "diamond recomputes == 2 x moves" "$PUSH"
check push 7 0               "loop renders == 0 (no stepping)"  "$PUSH"

check pause 3 $((qmoves * 2)) "channel firings == 2 x moves" "$PAUSE"
check pause 5 "$qmoves"       "coherent firings == moves"    "$PAUSE"
check pause 6 $((qmoves * 2)) "diamond recomputes == 2 x moves" "$PAUSE"
check pause 7 "$qmoves"       "loop renders == moves (the disciplined channel)" "$PAUSE"

# ---- the measured boundaries (the adjudication)
echo
check push  4 "$pmoves" "TORN == moves (C-Ta: every first-of-pair write exposes a half-applied world)" "$PUSH"
check pause 4 "$qmoves" "TORN == moves under the pause discipline (C-Tb: the auto-invoke seam is outside the loop's gate)" "$PAUSE"

# ---- the published numbers (recomputed, not trusted)
torn_push=$(echo "$PUSH" | awk -F, '{print $4}')
torn_pause=$(echo "$PAUSE" | awk -F, '{print $4}')
echo
echo "e2_tearing: published numbers (recomputed from the raw rows):"
echo "  push  : torn $torn_push / $pmoves moves — a 1:1 torn-announcement-per-logical-move rate"
echo "  pause : torn $torn_pause / $qmoves moves — the manual discipline changes nothing for the estimate-wired channel"
echo "  diamond: $((pmoves * 2)) recomputes for $pmoves moves — the multi-source glitch, counted"

if [ "$fail" -ne 0 ]; then
    echo
    echo "e2_tearing: FAIL — a registered boundary broke. Either the shipping engine gained a"
    echo "coherence mechanism (update this leg's adjudication and ADR-0035's criterion notes)"
    echo "or the instrument drifted. Investigate before citing the leg."
    exit 1
fi

echo
echo "e2_tearing: PASS — the registered reading holds: the shipping coherence hazard is"
echo "MEASURED real (criterion (a) fires: $torn_push torn aggregate announcements in"
echo "$pmoves logical moves, reproducibly), the named manual discipline does not cover the"
echo "estimate-wired channel, and the diamond double-fires per move."
exit 0
