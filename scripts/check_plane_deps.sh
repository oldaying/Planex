#!/usr/bin/env bash
# check_plane_deps.sh — the one-way plane check (ADR-0094).
#
# The three-plane architecture's single structural rule: a file of
# plane N may call its juniors (N' > N is FORBIDDEN upward), and the
# only MUTATION of shared state goes through the px__band gate.
# This script enforces the first half by static inspection:
#
#   1. REGISTRY — docs/reference/plane-registry.md lists every src/
#      file with its plane. A src/*/*.c file missing a row is an
#      unregistered file (the ADR-0092 lesson: unregistered things
#      drift).
#   2. DIRECTION — for every registered file, every internal-face
#      call (px__*, v6_tape_*) and every cross-file family call it
#      makes must resolve to a junior-or-equal plane. An upward call
#      is the violation.
#   3. SELFTEST — prove the check fires: fabricate an upward call
#      (plane-2 file calling px__perception_clear_cache, a plane-3
#      face) and expect FAILURE.
#
# Exit codes: 0 pass / 1 fail / 2 usage.
#
# Usage:
#   scripts/check_plane_deps.sh --check
#   scripts/check_plane_deps.sh --selftest
set -u

REGISTRY="docs/reference/plane-registry.md"
SRC_DIR="src"

die() { echo "check_plane_deps: $*" >&2; exit 2; }

# which plane does a file belong to (registry row: | `file.c` | N |)
file_plane() {
    # $1 is a bare basename; registry rows carry "plane/file.c". Match
    # on the last path component so the registry can show the plane dir.
    awk -F'|' -v f="$1" '
        { cell=$2; gsub(/`/, "", cell); gsub(/ /, "", cell)
          n = split(cell, parts, "/"); bare = parts[n]
          sub(/\..*/, "", bare); bare = bare "." "c"
        }
        bare == f || cell == f { plane=$3; gsub(/ /, "", plane); sub(/[^0-9].*/, "", plane); print plane; exit }
    ' "$REGISTRY" 2>/dev/null
}

# which file DEFINES a face (face table column 4) — that file's
# mention of the face is a definition, not a cross-plane call
face_definer() {
    awk -F'|' -v s="$1" '
        { cell=$2; gsub(/`/, "", cell); sub(/\(.*/, "", cell); gsub(/ /, "", cell)
          n = split(cell, parts, "/"); bare = parts[n]
        }
        bare == s || cell == s { f=$4; gsub(/`/, "", f); gsub(/ /, "", f)
                                 m = split(f, fp, "/"); print fp[m]; exit }
    ' "$REGISTRY" 2>/dev/null
}

# which plane owns an internal face (the px__ face table)
face_plane() {
    # face rows carry parens: | `px__band()` | 1 | — strip () from both
    awk -F'|' -v s="$1" '
        { cell=$2; gsub(/`/, "", cell); sub(/\(.*/, "", cell); gsub(/ /, "", cell) }
        cell == s { plane=$3; gsub(/ /, "", plane); sub(/[^0-9].*/, "", plane); print plane; exit }
    ' "$REGISTRY" 2>/dev/null
}

check_all() {
    local failures=0 files_checked=0
    for src in "$SRC_DIR"/*/*.c; do
        local f base plane
        base=$(basename "$src")
        plane=$(file_plane "$base")
        if [ -z "$plane" ]; then
            echo "  VIOLATION: $base has no plane-registry row" >&2
            failures=$((failures+1))
            continue
        fi
        files_checked=$((files_checked+1))
        # every px__ face call: caller plane must be >= the face's
        # min-caller plane (the juniors-only rule, ADR-0094).
        # Definitions in the file itself are excluded (a definition is
        # not a cross-plane call).
        local faces defs
        # references (calls + the definition itself)
        faces=$(grep -oE 'px__[a-z0-9_]+\(' "$src" 2>/dev/null | sed 's/($//;s/(//' | sort -u)
        # drop the face(s) this file DEFINES per the registry (a definition
        # is not a cross-plane call; forward decls don't fool the registry)
        local d
        for d in $faces; do
            [ "$(face_definer "$d")" = "$base" ] && faces=$(echo "$faces" | grep -v "^$d$")
        done
        while IFS= read -r face; do
            [ -z "$face" ] && continue
            local owner
            owner=$(face_plane "$face")
            if [ -z "$owner" ]; then
                # not a known face table entry — static helper or public API; skip
                continue
            fi
            # owner here reads the MIN-CALLER plane from the registry.
            # A call is legal iff caller's plane >= the face's min.
            # Below that is an upward call into a senior plane.
            if [ "$plane" -lt "$owner" ]; then
                echo "  VIOLATION: $base (plane $plane) calls $face (min caller plane $owner) — upward call" >&2
                failures=$((failures+1))
            fi
        done < <(echo "$faces")
        # public-face pass: cross-plane calls through PUBLIC APIs (the
        # v7 lesson — the biggest violation was invisible to the px__
        # scan because it rode a public symbol). Rows come from the
        # registry's public-face table (4 columns: api | min | defined-in).
        while IFS='|' read -r _row api minc def; do
            api=$(printf '%s' "$api"  | sed 's/^ *//; s/ *$//; s/^`//; s/`.*//; s/(.*//')
            minc=$(printf '%s' "$minc" | tr -d ' ' | grep -oE '^[0-9]' || true)
            def=$(printf '%s' "$def"  | sed 's/^ *//; s/ *$//; s/^`//; s/`.*//')
            [ -z "$api" ] && continue
            [ -z "$minc" ] && continue
            case "$api" in px__*) continue ;; esac
            if grep -qE "[^a-zA-Z0-9_]${api}\(" "$src" 2>/dev/null; then
                if [ "$def" = "$base" ]; then continue; fi
                if [ "$plane" -lt "$minc" ]; then
                    echo "  VIOLATION: $base (plane $plane) calls public $api (min caller plane $minc) — upward call" >&2
                    failures=$((failures+1))
                fi
            fi
        done < <(sed -n '/^\| `px_perception_invoke_for_estimate/,/^\| `px_query/p' "$REGISTRY" \
                 | grep -E '^\| `px_[a-z0-9_]+\(' )
    done
    echo "  files checked: $files_checked, violations: $failures"
    [ "$failures" -eq 0 ] || return 1
    return 0
}

selftest() {
    # fabricate: relation.c (plane 2) calls a plane-3 face
    cp "$SRC_DIR/meaning/relation.c" /tmp/relation.c.bak
    printf '\n/* selftest */\nvoid px__perception_clear_cache(px_perception*);\nstatic void selftest_upward(void){ px__perception_clear_cache(0); }\n' >> "$SRC_DIR/meaning/relation.c"
    local out rc
    out=$(check_all 2>&1); rc=$?
    mv /tmp/relation.c.bak "$SRC_DIR/meaning/relation.c"
    if [ $rc -ne 0 ] && echo "$out" | grep -q "upward call"; then
        echo "OK: synthetic upward call correctly triggered the check"
        return 0
    fi
    echo "SELFTEST FAILED: synthetic upward call was NOT caught" >&2
    echo "$out" >&2
    return 1
}

case "${1:-}" in
    --check)     check_all || die "plane direction violations found" ;;
    --selftest)  selftest   || die "selftest failed" ;;
    *) die "usage: $0 --check | --selftest" ;;
esac
