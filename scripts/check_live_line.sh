#!/usr/bin/env bash
# scripts/check_live_line.sh — the live docs describe the shipping line
# (ADR-0133). Three rules over the LIVE documents (the scope list below;
# history/, research/ and decisions/ are records and are out of scope; the
# glossary and the deprecation registry name retired symbols by design):
#
#   Rule 1 — no retired identifier (a `px_*` call, a `PX_*` constant) unless
#            the line carries an auditable marker: <!-- retired-allow: reason -->
#            (the check_stale_abstraction_count.sh `stale-allow` precedent).
#   Rule 2 — every `world_*(` function a live document names in call form is
#            declared in include/planex/world.h.
#   Rule 3 — every LIVING document's "Applies to" stamp (read from its first
#            12 lines) is the release the tree is on (PLANEX_VERSION), unless
#            the stamp line carries <!-- historical-stamp: reason -->.
#            A document that describes another release is history and lives
#            in history/.
#
# Modes:
#   --check      (default) exit 1 on any violation
#   --report     always exit 0; prints every violation
#   --synthetic  prove each rule fires on a planted violation (ADR-0014's
#                falsifiability demonstration): builds a scratch tree with one
#                violation per rule and fails if any rule fails to fire
#
# Usage: scripts/check_live_line.sh [--check|--report|--synthetic]
set -euo pipefail

REPO_ROOT="$(git rev-parse --show-toplevel 2>/dev/null || pwd)"

mode="check"
case "${1:-}" in
    --check|"") mode="check" ;;
    --report)   mode="report" ;;
    --synthetic) mode="synthetic" ;;
    -h|--help)  sed -n '2,30p' "$0"; exit 0 ;;
    *) echo "Usage: $0 [--check|--report|--synthetic]" >&2; exit 2 ;;
esac

# the live scope (relative to a root); globs are prefixed with the root so
# they expand under it, not under the invoking directory
live_docs() {          # $1 = root
    local r="$1" f
    for f in "$r/README.md" "$r/CONTRIBUTING.md" "$r/docs/README.md" "$r/docs/faq.md" \
             "$r"/docs/how-to/*.md "$r"/docs/tutorials/*.md \
             "$r"/docs/concepts/canonical/*.md "$r"/docs/concepts/state/*.md \
             "$r"/docs/concepts/speculation/*.md "$r"/docs/staging/*.md \
             "$r/docs/reference/README.md" "$r/docs/reference/api.md" \
             "$r/docs/reference/testing.md"; do
        [[ -f "$f" ]] && echo "$f"
    done
}

# the stamped scope (Rule 3): living documents that state a release
stamped_docs() {       # $1 = root
    local r="$1" f
    for f in "$r/docs/README.md" "$r/docs/faq.md" "$r"/docs/how-to/*.md "$r"/docs/tutorials/*.md \
             "$r"/docs/concepts/canonical/*.md "$r"/docs/concepts/state/*.md \
             "$r/docs/reference/api.md" "$r/docs/reference/testing.md"; do
        [[ -f "$f" ]] && echo "$f"
    done
}

# scan a root: prints one line per violation; returns 1 when any rule fired.
scan() {               # $1 = root ; expects violations printed
    local r="$1" f n total=0 header version
    header="$r/include/planex/world.h"
    if [[ ! -f "$header" ]]; then
        echo "check_live_line: $header not found under $r" >&2
        return 2
    fi
    version="$(sed -n 's/^#define PLANEX_VERSION "\(.*\)"/\1/p' "$header")"

    # Rule 1
    while IFS= read -r f; do
        [[ -z "$f" ]] && continue
        while IFS= read -r line; do
            echo "$f:$line :: Rule 1 :: retired identifier without a retired-allow marker"
            total=$((total + 1))
        done < <(grep -nE "px_[a-z0-9_]+\(|\bPX_[A-Z0-9_]+\b" "$f" 2>/dev/null \
                  | grep -v "retired-allow:" || true)
    done < <(live_docs "$r")

    # Rule 2
    while IFS= read -r f; do
        [[ -z "$f" ]] && continue
        while IFS= read -r name; do
            [[ -z "$name" ]] && continue
            grep -qE "\b${name}[[:space:]]*\(" "$header" || {
                echo "$f :: Rule 2 :: world_* call not declared in world.h: ${name}("
                total=$((total + 1))
            }
        done < <(grep -ohE "world_[a-z0-9_]+\(" "$f" 2>/dev/null | sort -u | sed 's/($//')
    done < <(live_docs "$r")

    # Rule 3
    while IFS= read -r f; do
        [[ -z "$f" ]] && continue
        line="$(head -n 12 "$f" | grep -E "Applies to" | grep -v "historical-stamp:" | head -1 || true)"
        [[ -z "$line" ]] && continue
        stamp="$(grep -oE "v[0-9]+(\.[0-9]+)*" <<<"$line" | head -1)"
        [[ -z "$stamp" ]] && continue
        if [[ "v$version" != "$stamp" ]]; then
            echo "$f :: Rule 3 :: Applies-to stamp $stamp, tree at v$version (update the stamp, or move the doc to history/)"
            total=$((total + 1))
        fi
    done < <(stamped_docs "$r")

    [[ $total -gt 0 ]] && return 1
    return 0
}

tmp_synthetic=""
run_synthetic() {
    local rc tmp
    tmp="$(mktemp -d)"
    tmp_synthetic="$tmp"
    trap 'rm -rf "$tmp_synthetic"' EXIT
    mkdir -p "$tmp/include/planex" "$tmp/docs/concepts/state" "$tmp/docs/how-to"
    printf '#define PLANEX_VERSION "9.9.9"\nint world_ok(void);\n' > "$tmp/include/planex/world.h"
    printf '# T\n\n> **Applies to**: v9.9.9.\n\nCall px_retired_thing().\n' > "$tmp/README.md"
    printf '# S\n\n> **Applies to**: v0.0.1.\n' > "$tmp/docs/concepts/state/stale.md"
    printf '# H\n\n> **Applies to**: v9.9.9.\n\nA doc naming world_does_not_exist().\n' > "$tmp/docs/how-to/x.md"
    set +e
    out="$(scan "$tmp")"; rc=$?
    set -e
    local r1 r2 r3
    r1="$(grep -c "Rule 1" <<<"$out" || true)"
    r2="$(grep -c "Rule 2" <<<"$out" || true)"
    r3="$(grep -c "Rule 3" <<<"$out" || true)"
    if [[ $rc -ne 0 && $r1 -ge 1 && $r2 -ge 1 && $r3 -ge 1 ]]; then
        echo "check_live_line --synthetic: PASS (planted violations fired: Rule 1 x$r1, Rule 2 x$r2, Rule 3 x$r3)"
        return 0
    fi
    echo "check_live_line --synthetic: FAIL — a rule did not fire (rc=$rc; Rule 1 x$r1, Rule 2 x$r2, Rule 3 x$r3)" >&2
    echo "$out" >&2
    return 1
}

cd "$REPO_ROOT"
case "$mode" in
    check)
        if out="$(scan "$REPO_ROOT")"; then
            echo "check_live_line: PASS — live docs describe the shipping line ($(live_docs "$REPO_ROOT" | wc -l) live, $(stamped_docs "$REPO_ROOT" | wc -l) stamped)."
        else
            echo "$out"
            echo "check_live_line: $(wc -l <<<"$out") violation(s) — the live docs must describe the shipping line (ADR-0133)."
            exit 1
        fi
        ;;
    report)
        scan "$REPO_ROOT" || true
        echo "check_live_line: report complete."
        ;;
    synthetic)
        run_synthetic
        ;;
esac
