#!/usr/bin/env bash
# scripts/check_doc_freshness.sh
#
# The doc-side freshness gate: machine-checks the authoritative
# MARKDOWN documents against their .c/.h twins, so a drift that
# lands only on one side of the pair is a CI failure instead of a
# silent contradiction.
#
# Why this gate exists (the 2026-12 essence cross-check's finding):
# the existing gates verify the .c side (test_completeness recomputes
# the corpus distribution; the leak-budget gates count source), but
# NOTHING verified the markdown side — and four authoritative docs
# (glossary, corpus summary, version constant, first how-to) had
# drifted while every gate stayed green. Gate blind spots are a
# "credit leak" for a project whose core asset is claims == reality.
#
# Three checks (each pairs a markdown document with its machine twin):
#
#   1. Version pairing: docs/reference/glossary.md's "Applies to:
#      vX.Y.Z" line must equal PLANEX_VERSION in
#      include/planex/planex.h. (The glossary drifted at v0.4 for
#      four versions before anyone noticed.)
#
#   2. Distribution pairing: docs/reference/ui-pattern-corpus.md's
#      Grand Summary Total row (clean/forced/cannot) must equal
#      tests/test_completeness.c's EXPECTED_CLEAN/FORCED/CANNOT
#      constants. (The corpus's own closing rule says "both this
#      corpus and the test must be updated in the same commit" —
#      this gate machine-checks the markdown half of that rule.)
#
#   3. ADR existence: every ADR-NNNN cited anywhere under docs/ must
#      exist as a file under docs/decisions/{proposed,validated,
#      accepted,deferred,deprecated,superseded}/. (A cited-but-missing
#      ADR is a broken promise in an auditable system.) ONE exemption:
#      ADR-0015 is the permanently retired synthetic number reserved
#      by tests/synthetic_adr_0015.md for the essence gate's
#      falsifiability demonstration (see docs/decisions/README.md:
#      "the number is retired, not missing — no real ADR will ever
#      carry it").
#
# Modes (house style: a gate must be proven to fire):
#   --check      run the three checks against the repo. Exit 0 = pass,
#                exit 1 = at least one drift found.
#   --synthetic  plant all three violations in a temp copy of the
#                tree and run the same checks against it; the gate
#                MUST report them (exit 1 from the check is the pass
#                condition here — mirrors check_essence_admission's
#                --synthetic falsifiability demonstration).
#
# Pure shell + grep/sed; no toolchain dependencies.

set -u

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

# Resolve ADR-NNNN -> file path within a root.
find_adr() {
    local root="$1" adr="$2" hit
    hit="$(find "$root/docs/decisions" -name "${adr}-*.md" -print -quit 2>/dev/null)"
    printf '%s' "$hit"
}

# Extract the version triple from planex.h.
planex_version() {
    sed -n 's/^#define PLANEX_VERSION "\(.*\)"$/\1/p' "$1/include/planex/planex.h" | head -1
}

# Extract the "Applies to" version from glossary.md.
glossary_version() {
    grep -m1 'Applies to' "$1/docs/reference/glossary.md" \
        | grep -oE '[0-9]+\.[0-9]+(\.[0-9]+)?' | head -1
}

# Extract the Grand Summary Total row's three counts from the corpus.
corpus_totals() {
    grep -m1 '^| \*\*Total\*\*' "$1/docs/reference/ui-pattern-corpus.md" \
        | grep -oE '[0-9]+' | head -3 | tr '\n' ' ' | sed 's/ $//'
}

# Extract the EXPECTED_* counts from test_completeness.c.
completeness_totals() {
    local f="$1/tests/test_completeness.c"
    local clean forced cannot
    clean=$(sed -n 's/^#define EXPECTED_CLEAN[[:space:]]*\([0-9]*\).*$/\1/p' "$f" | head -1)
    forced=$(sed -n 's/^#define EXPECTED_FORCED[[:space:]]*\([0-9]*\).*$/\1/p' "$f" | head -1)
    cannot=$(sed -n 's/^#define EXPECTED_CANNOT[[:space:]]*\([0-9]*\).*$/\1/p' "$f" | head -1)
    printf '%s %s %s' "$clean" "$forced" "$cannot"
}

# The three checks, parameterized by root so --synthetic can run the
# same code on a planted copy. Prints one line per finding; returns
# the number of findings.
run_checks() {
    local root="$1"
    local fails=0

    # 1. Version pairing: glossary "Applies to" == PLANEX_VERSION.
    local pv gv
    pv="$(planex_version "$root")"
    gv="$(glossary_version "$root")"
    if [ -z "$pv" ]; then
        echo "check_doc_freshness: PLANEX_VERSION not found in planex.h (root $root)"
        fails=$((fails + 1))
    elif [ -z "$gv" ]; then
        echo "check_doc_freshness: glossary.md 'Applies to' version not found (root $root)"
        fails=$((fails + 1))
    elif [ "$pv" != "$gv" ]; then
        echo "check_doc_freshness: DRIFT — glossary.md says v$gv but planex.h PLANEX_VERSION is $pv."
        echo "  Fix: update docs/reference/glossary.md's 'Applies to' line to v$pv (or cut the release)."
        fails=$((fails + 1))
    fi

    # 2. Distribution pairing: corpus Grand Summary == test constants.
    local ct kt
    ct="$(corpus_totals "$root")"
    kt="$(completeness_totals "$root")"
    if [ -z "$ct" ] || [ -z "$kt" ]; then
        echo "check_doc_freshness: could not read corpus totals ('$ct') or completeness constants ('$kt')"
        fails=$((fails + 1))
    elif [ "$ct" != "$kt" ]; then
        echo "check_doc_freshness: DRIFT — corpus Grand Summary ($ct) != test_completeness constants ($kt)."
        echo "  Fix: re-verdicts update BOTH docs/reference/ui-pattern-corpus.md and tests/test_completeness.c in the same commit (the closing rule)."
        fails=$((fails + 1))
    fi

    # 3. ADR existence: every ADR-NNNN cited under docs/ exists on disk.
    local missing=0 cited=0 adr path
    while IFS= read -r adr; do
        cited=$((cited + 1))
        path="$(find_adr "$root" "$adr")"
        if [ -z "$path" ]; then
            echo "check_doc_freshness: BROKEN PROMISE — $adr is cited under docs/ but no decisions/*/$adr-*.md exists."
            missing=$((missing + 1))
        fi
    done < <(grep -rhoE 'ADR-[0-9]{4}' "$root/docs" 2>/dev/null \
              | sort -u \
              | grep -v '^ADR-0015$')  # the retired synthetic number
    if [ "$missing" -gt 0 ]; then
        fails=$((fails + 1))
    fi

    [ "$fails" -eq 0 ] && echo "check_doc_freshness: PASS — glossary==planex.h ($pv), corpus==completeness ($kt), $cited cited ADRs all resolve."
    return "$fails"
}

mode="${1:---check}"

case "$mode" in
--check)
    run_checks "$REPO_ROOT"
    rc=$?
    if [ "$rc" -gt 0 ]; then
        echo "check_doc_freshness: FAIL — $rc drift(s) found. Claims must match reality on BOTH sides."
        exit 1
    fi
    exit 0
    ;;
--synthetic)
    # Plant all three violations in a temp copy; the gate must fire.
    TMP="$(mktemp -d)"
    trap 'rm -rf "$TMP"' EXIT
    mkdir -p "$TMP/docs/reference" "$TMP/docs/decisions/accepted" \
             "$TMP/tests" "$TMP/include/planex"
    cp "$REPO_ROOT/include/planex/planex.h" "$TMP/include/planex/planex.h"
    cp "$REPO_ROOT/tests/test_completeness.c" "$TMP/tests/test_completeness.c"
    cp "$REPO_ROOT/docs/reference/glossary.md" "$TMP/docs/reference/glossary.md"
    cp "$REPO_ROOT/docs/reference/ui-pattern-corpus.md" "$TMP/docs/reference/ui-pattern-corpus.md"
    # A pre-existing ADR dir content is irrelevant; citation target ADR-9999 does not exist.
    echo "## filler" > "$TMP/docs/decisions/accepted/ADR-0001-filler.md"

    # Violation 1: glossary version drift.
    sed -i 's/> \*\*Applies to\*\*: [0-9.]*/> **Applies to**: v0.0.1/' "$TMP/docs/reference/glossary.md"
    # Violation 2: corpus distribution drift (Total row off by one).
    sed -i 's/^| \*\*Total\*\* | \*\*[0-9]*\*\* | \*\*[0-9]*\*\* | \*\*[0-9]*\*\* | \*\*[0-9]*\*\* |$//' "$TMP/docs/reference/ui-pattern-corpus.md"
    echo '| **Total** | **1** | **2** | **3** | **68** |' >> "$TMP/docs/reference/ui-pattern-corpus.md"
    # Violation 3: cite a nonexistent ADR.
    printf '\nSee [ADR-9999](never-proposed.md) for nothing.\n' >> "$TMP/docs/reference/ui-pattern-corpus.md"

    out="$(run_checks "$TMP")"
    rc=$?
    echo "$out"
    if [ "$rc" -ge 3 ]; then
        echo "OK: synthetic case correctly triggered the gate (expected >=3 findings, got $rc)."
        exit 0
    fi
    echo "check_doc_freshness: SYNTHETIC FAILURE — the gate did not catch all planted violations (got $rc of 3)."
    exit 1
    ;;
*)
    echo "usage: $0 [--check|--synthetic]" >&2
    exit 2
    ;;
esac
