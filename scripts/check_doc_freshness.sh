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
# Four checks (each pairs a markdown document with its machine twin):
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
#   5. Kernel-vocabulary pairing (the 2026-12-15 docs-vs-kernel
#      consistency audit, ADR-0088): the kernel substrate's core
#      vocabulary (band/tape, entry, cursor, fold, justification)
#      must be defined in the glossary — the kernel shipped in
#      v0.6 (ADR-0056) and the glossary carried none of its
#      vocabulary. A checked doc that mentions the substrate and a
#      glossary without its vocabulary is a silent contradiction.
#
#   6. Header-status pairing (same audit): planex.h's "Status: vX"
#      comment must equal its own PLANEX_VERSION define — the v0.8
#      audit found the comment at v0.8.0 while the define said
#      0.10.6, a self-contradiction inside one file.
#
#   4. Enum-claim pairing (the 2026-12-04 cognitive-dimensions
#      audit's open record, landed): every uppercase PX_/PLANEX_
#      identifier CLAIMED in the checked markdown must exist on the
#      machine surface — the public headers (enum members, macros,
#      constants) plus the build-surface compile flags (Makefile -D,
#      CMakeLists definitions, the #if defined()/ifdef guards in
#      src/, where a flag acquires machine meaning). The drift class
#      the audit caught by hand: two docs claimed a PX_REL_BELOW
#      member px_rel_kind never had. Family-prefix mentions (a token
#      ending in `_`, written `PX_REL_*` style) require at least one
#      defined identifier with that prefix. Historical classes are
#      exempt entirely (the check_stale_abstraction_count exemption
#      set: ADRs, the changelog, frozen research snapshots, history/,
#      staging/ — accurate snapshots of their era). A legitimate
#      historical mention in a CHECKED doc (e.g. an audit note that
#      records the fix by naming the drifted member) carries an
#      inline `<!-- enum-allow: reason -->` on the same line — an
#      auditable exemption, not a blanket one (the stale-allow /
#      fresh-allow precedent).
#
# Modes (house style: a gate must be proven to fire):
#   --check      run the four checks against the repo. Exit 0 = pass,
#                exit 1 = at least one drift found.
#   --synthetic  plant all four violations in a temp copy of the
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

# The kernel vocabulary check 5 requires in the glossary: the
# machine-surface symbol per term (tape_kernel.h) plus the glossary
# anchor. Order: term, machine symbol, glossary anchor id.
KERNEL_VOCAB_REQUIREMENTS=(
    "band:PXTape:band"
    "entry:PXTapeEntry:entry"
    "cursor:Seq cursor:cursor"
    "fold:px_tape_fold:fold"
    "justification:just:justification"
)

# Extract the "Status: vX" version from planex.h's header comment.
planex_status_version() {
    grep -m1 'Status: v' "$1/include/planex/planex.h" \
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

# The enum-claim definition universe: the machine surface a doc claim
# is checked against. Public headers + build-surface compile flags.
enum_universe() {
    {
        grep -rhoE '\b(PX|PLANEX)_[A-Z][A-Z0-9_]*' "$1"/include/planex/*.h 2>/dev/null
        grep -ohE '\-D(PX|PLANEX)_[A-Z][A-Z0-9_]*' "$1"/Makefile 2>/dev/null | sed 's/^-D//'
        grep -ohE '\b(PX|PLANEX)_[A-Z][A-Z0-9_]*' "$1"/CMakeLists.txt 2>/dev/null
        grep -hoE 'defined\(?(PX|PLANEX)_[A-Z][A-Z0-9_]*|#if(def|ndef) +(PX|PLANEX)_[A-Z][A-Z0-9_]*' \
            "$1"/src/*/*.c "$1"/src/*.c 2>/dev/null | grep -oE '\b(PX|PLANEX)_[A-Z][A-Z0-9_]*'
    } | sort -u
}

# The checked markdown for the enum-claim pairing: repo docs minus the
# historical classes (the check_stale_abstraction_count exemption set).
enum_checked_docs() {
    find "$1" -name '*.md' -type f \
        -not -path '*/.git/*' \
        -not -path '*/docs/decisions/*' \
        -not -path '*/docs/research/*' \
        -not -path '*/docs/concepts/history/*' \
        -not -path '*/docs/staging/*' \
        -not -name 'changelog.md'
}

# The four checks, parameterized by root so --synthetic can run the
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

    # 5. Kernel-vocabulary pairing: the substrate's core terms are
    #    defined in the glossary (machine symbol on the surface,
    #    anchor resolvable in glossary.md).
    local kv kv_fail=0
    for kv in "${KERNEL_VOCAB_REQUIREMENTS[@]}"; do
        IFS=':' read -r term symbol anchor <<< "$kv"
        if ! grep -qE "\b$symbol\b" "$root/include/planex/tape_kernel.h" 2>/dev/null; then
            echo "check_doc_freshness: KERNEL-VOCAB STALE — term '$term' requires machine symbol '$symbol' in tape_kernel.h, not found (root $root)."
            kv_fail=$((kv_fail + 1))
        fi
        if ! grep -q "<a id=\"$anchor\"></a>" "$root/docs/reference/glossary.md" 2>/dev/null; then
            echo "check_doc_freshness: KERNEL-VOCAB MISSING — term '$term' has no glossary entry (anchor '$anchor' not in docs/reference/glossary.md)."
            kv_fail=$((kv_fail + 1))
        fi
    done
    if [ "$kv_fail" -gt 0 ]; then
        echo "check_doc_freshness: $kv_fail kernel-vocabulary finding(s). Fix: add the term to the glossary (see ADR-0088) or update the required symbol."
        fails=$((fails + 1))
    fi

    # 6. Header-status pairing: planex.h's Status comment == its define.
    local sv
    sv="$(planex_status_version "$root")"
    if [ -z "$sv" ]; then
        echo "check_doc_freshness: planex.h 'Status: v' comment not found (root $root)."
        fails=$((fails + 1))
    elif [ "$sv" != "$pv" ]; then
        echo "check_doc_freshness: DRIFT — planex.h Status comment says v$sv but its own PLANEX_VERSION is $pv (a self-contradiction in one file)."
        fails=$((fails + 1))
    fi

    # 3. ADR existence: every ADR-NNNN cited under docs/ exists on disk.
    # Retired synthetic numbers, exempt from the existence check:
    #   ADR-0015 — tests/synthetic_adr_0015.md (ADR-0014's committed
    #   synthetic); ADR-0038 / ADR-0039 — ADR-0036's replayable
    #   paradigm-check demonstration (its Validation section quotes
    #   both synthetic files verbatim). Retired, not available — the
    #   ADR-0015 pattern. This check postdates ADR-0024's
    #   replay-from-section choice, under which a permanently cited
    #   not-yet-real number would fail CI forever; the retirement is
    #   the honest reconciliation, recorded in the ADR index header.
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
              | grep -vE '^(ADR-0015|ADR-0038|ADR-0039)$')  # the retired synthetic numbers
    if [ "$missing" -gt 0 ]; then
        fails=$((fails + 1))
    fi

    # 4. Enum-claim pairing: every uppercase PX_/PLANEX_ identifier
    #    claimed in the checked docs exists on the machine surface
    #    (the audit's open record, mechanized). Historical classes are
    #    exempt; a legitimate historical mention in a checked doc
    #    carries an inline <!-- enum-allow: reason --> marker.
    local uni_tmp claims_tmp enum_claims enum_docs enum_findings uni_n
    uni_tmp="$(mktemp)"; claims_tmp="$(mktemp)"
    enum_universe "$root" > "$uni_tmp"
    enum_claims=0; enum_docs=0; enum_findings=0
    if [ ! -s "$uni_tmp" ]; then
        echo "check_doc_freshness: enum-claim definition universe is empty (root $root) — gate misconfigured, not green"
        fails=$((fails + 1))
    else
        while IFS= read -r doc; do
            enum_docs=$((enum_docs + 1))
            grep -nE '\b(PX|PLANEX)_[A-Z][A-Z0-9_]*' "$doc" 2>/dev/null \
                | grep -v '<!-- enum-allow:' \
                | while IFS= read -r hit; do
                    ln="${hit%%:*}"
                    printf '%s\n' "${hit#*:}" | grep -oE '\b(PX|PLANEX)_[A-Z][A-Z0-9_]*' | sort -u \
                        | while IFS= read -r tok; do
                            printf '%s|%s|%s\n' "${doc#"$root"/}" "$ln" "$tok"
                        done
                  done >> "$claims_tmp"
        done < <(enum_checked_docs "$root")
        while IFS='|' read -r doc ln tok; do
            enum_claims=$((enum_claims + 1))
            if printf '%s' "$tok" | grep -q '_$'; then
                # family-prefix mention (written PX_REL_* style)
                if ! grep -q "^$tok" "$uni_tmp"; then
                    echo "check_doc_freshness: PHANTOM FAMILY — $doc:$ln writes the prefix $tok* but no defined identifier starts with it."
                    enum_findings=$((enum_findings + 1))
                fi
            elif ! grep -qxF "$tok" "$uni_tmp"; then
                echo "check_doc_freshness: PHANTOM CLAIM — $doc:$ln claims $tok but no public header or build flag defines it."
                enum_findings=$((enum_findings + 1))
            fi
        done < "$claims_tmp"
        if [ "$enum_findings" -gt 0 ]; then
            echo "check_doc_freshness: $enum_findings phantom enum-claim(s) found. Fix: the doc claims an identifier the machine surface does not define — correct the doc, or mark a legitimate historical mention with <!-- enum-allow: reason -->."
            fails=$((fails + 1))
        fi
    fi
    uni_n="$(wc -l < "$uni_tmp")"
    rm -f "$uni_tmp" "$claims_tmp"

    [ "$fails" -eq 0 ] && echo "check_doc_freshness: PASS — glossary==planex.h ($pv), corpus==completeness ($kt), status==version ($sv), 5 kernel-vocab terms glossary'd, $cited cited ADRs all resolve, $enum_claims enum-claims across $enum_docs checked docs all resolve ($uni_n identifiers on the machine surface)."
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
    # Plant all four violations in a temp copy; the gate must fire.
    TMP="$(mktemp -d)"
    trap 'rm -rf "$TMP"' EXIT
    mkdir -p "$TMP/docs/reference" "$TMP/docs/decisions/accepted" \
             "$TMP/tests" "$TMP/include/planex" "$TMP/src"
    # The full enum-claim definition surface, so check 4 behaves on the
    # planted copy exactly as it does on the real tree.
    cp "$REPO_ROOT"/include/planex/*.h "$TMP/include/planex/"
    cp "$REPO_ROOT/Makefile" "$REPO_ROOT/CMakeLists.txt" "$TMP/"
    cp "$REPO_ROOT"/src/*/*.c "$REPO_ROOT"/src/*.c "$TMP/src/" 2>/dev/null || true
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
    # Violation 4: an unmarked phantom enum claim — the audit's own
    # drift class (PX_REL_BELOW never existed in px_rel_kind; the
    # corpus copy's real audit note carries the enum-allow marker, the
    # planted line deliberately does not).
    printf '\nSee the `PX_REL_BELOW` relation kind — the planted drift the enum-claim check exists to catch.\n' \
        >> "$TMP/docs/reference/ui-pattern-corpus.md"

    # Violation 5: remove a kernel-vocab glossary anchor (the audit's
    # own drift class — the kernel shipped, the glossary never caught up).
    sed -i '/<a id="fold"><\/a>/d' "$TMP/docs/reference/glossary.md"
    # Violation 6: header-status self-contradiction.
    sed -i 's/^ \* Status: v[0-9.]*/ * Status: v0.0.1/' "$TMP/include/planex/planex.h"

    out="$(run_checks "$TMP")"
    rc=$?
    echo "$out"
    if [ "$rc" -ge 6 ]; then
        echo "OK: synthetic case correctly triggered the gate (expected >=6 findings, got $rc)."
        exit 0
    fi
    echo "check_doc_freshness: SYNTHETIC FAILURE — the gate did not catch all planted violations (got $rc of 6)."
    exit 1
    ;;
*)
    echo "usage: $0 [--check|--synthetic]" >&2
    exit 2
    ;;
esac
