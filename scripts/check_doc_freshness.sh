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
# Five checks (each pairs a markdown document with its machine twin):
#
#   1. Version pairing: docs/reference/glossary.md's "Applies to:
#      vX.Y.Z" line must equal PLANEX_VERSION in the shipping
#      header. (The glossary drifted at v0.4 for four versions
#      before anyone noticed.) Since ADR-0098 the shipping header
#      is include/planex/world.h (planex.h retired with the legacy
#      face).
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
#      consistency audit, ADR-0088; repointed at the world kernel by
#      ADR-0098): the kernel's core vocabulary (world, entry, cursor,
#      fold, justification, tick) must be defined in the glossary —
#      a checked doc that mentions the substrate and a glossary
#      without its vocabulary is a silent contradiction.
#
#   6. Header-status pairing (same audit, repointed): the shipping
#      header's "Status: vX" comment must equal its own
#      PLANEX_VERSION define — a self-contradiction inside one file
#      is drift no matter which face carries it.
#
#   7. Law-count pairing (the 2026-12-30 audit's finding: the
#      glossary claimed a "188-law battery" while the battery ran
#      203 and REPOSITORY_MAP said 203 — a drift class the version
#      pairing cannot see): every CURRENT-STATE law-count claim
#      ("N-law battery", "(N laws, one per claim)") in the live
#      docs (README, TESTING, api, testing, glossary, architecture)
#      must equal the battery's actual LAW( count in
#      tests/test_world.c. Historical records (changelog, ADRs,
#      UPGRADING, research, REPOSITORY_MAP's retired rows) are
#      exempt — their counts were true when written.
#
#   8. Verification census pairing (ADR-0121): the charter's census
#      rows — laws, mutants, campaign ops and invariants, the sum of
#      the coverage floors — must equal the artifacts' counts. A count
#      is written once; comments and workflow names point at the census.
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
#      staging/, and since ADR-0098 instruments/ — the frozen
#      research strata whose px_-era records describe the archived
#      tree, not the shipping one). A legitimate historical mention
#      in a CHECKED doc (e.g. an audit note that records the fix by
#      naming the drifted member) carries an inline
#      `<!-- enum-allow: reason -->` on the same line — an auditable
#      exemption, not a blanket one.
#
# RETIRED at v0.11.0 (ADR-0098): check 2, the corpus-distribution
# pairing (ui-pattern-corpus.md's Grand Summary vs
# tests/test_completeness.c's EXPECTED_* constants) — the corpus
# test was a legacy program and left the tree with the band-kernel
# line; the corpus document is frozen as a v0.10-era record. The
# pairing had no twins left to pair.
#
# Modes (house style: a gate must be proven to fire):
#   --check      run the checks against the repo. Exit 0 = pass,
#                exit 1 = at least one drift found.
#   --synthetic  plant the violations in a temp copy of the tree and
#                run the same checks against it; the gate MUST report
#                them (exit 1 from the check is the pass condition
#                here — mirrors check_essence_admission's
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

# Extract the version triple from the shipping header (world.h since
# ADR-0098; planex.h retired with the legacy face).
HEADER_REL="include/planex/world.h"
planex_version() {
    sed -n 's/^#define PLANEX_VERSION "\(.*\)"$/\1/p' "$1/$HEADER_REL" | head -1
}

# Extract the "Applies to" version from glossary.md.
glossary_version() {
    grep -m1 'Applies to' "$1/docs/reference/glossary.md" \
        | grep -oE '[0-9]+\.[0-9]+(\.[0-9]+)?' | head -1
}

# The kernel vocabulary check 5 requires in the glossary: the
# machine-surface symbol per term (the shipping kernel's header —
# world.h since ADR-0098) plus the glossary anchor. Order: term,
# machine symbol, glossary anchor id.
KERNEL_VOCAB_REQUIREMENTS=(
    "world:world_open:world"
    "entry:world_entry:entry"
    "cursor:world_undo:cursor"
    "fold:world_fold:fold"
    "justification:world_why:justification"
    "tick:world_now:tick"
)

# Extract the "Status: vX" version from the shipping header's
# header comment.
planex_status_version() {
    grep -m1 'Status: v' "$1/$HEADER_REL" \
        | grep -oE '[0-9]+\.[0-9]+(\.[0-9]+)?' | head -1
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
# historical classes (the check_stale_abstraction_count exemption
# set, plus instruments/ since ADR-0098 — the frozen research strata
# whose px_-era records describe the archived legacy tree).
enum_checked_docs() {
    find "$1" -name '*.md' -type f \
        -not -path '*/.git/*' \
        -not -path '*/docs/decisions/*' \
        -not -path '*/docs/research/*' \
        -not -path '*/docs/concepts/history/*' \
        -not -path '*/docs/staging/*' \
        -not -path '*/instruments/*' \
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
        echo "check_doc_freshness: PLANEX_VERSION not found in $HEADER_REL (root $root)"
        fails=$((fails + 1))
    elif [ -z "$gv" ]; then
        echo "check_doc_freshness: glossary.md 'Applies to' version not found (root $root)"
        fails=$((fails + 1))
    elif [ "$pv" != "$gv" ]; then
        echo "check_doc_freshness: DRIFT — glossary.md says v$gv but $HEADER_REL PLANEX_VERSION is $pv."
        echo "  Fix: update docs/reference/glossary.md's 'Applies to' line to v$pv (or cut the release)."
        fails=$((fails + 1))
    fi

    # (Check 2 — the corpus-distribution pairing — retired at v0.11.0
    # by ADR-0098, with the legacy corpus test it paired against. See
    # the header comment's RETIRED note.)

    # 5. Kernel-vocabulary pairing: the kernel's core terms are
    #    defined in the glossary (machine symbol on the surface,
    #    anchor resolvable in glossary.md).
    local kv kv_fail=0
    for kv in "${KERNEL_VOCAB_REQUIREMENTS[@]}"; do
        IFS=':' read -r term symbol anchor <<< "$kv"
        if ! grep -qE "\b$symbol\b" "$root/$HEADER_REL" 2>/dev/null; then
            echo "check_doc_freshness: KERNEL-VOCAB STALE — term '$term' requires machine symbol '$symbol' in $HEADER_REL, not found (root $root)."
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

    # 6. Header-status pairing: the shipping header's Status comment
    #    == its own define.
    local sv
    sv="$(planex_status_version "$root")"
    if [ -z "$sv" ]; then
        echo "check_doc_freshness: $HEADER_REL 'Status: v' comment not found (root $root)."
        fails=$((fails + 1))
    elif [ "$sv" != "$pv" ]; then
        echo "check_doc_freshness: DRIFT — $HEADER_REL Status comment says v$sv but its own PLANEX_VERSION is $pv (a self-contradiction in one file)."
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

    # 7. Law-count pairing: the live docs' current-state claims must
    #    equal the battery's actual LAW( count.
    local battery_laws lc_f lc_ln lc_n lc_ok=0
    battery_laws="$(grep -c 'LAW("' "$root/tests/test_world.c" 2>/dev/null || true)"
    [ -z "$battery_laws" ] && battery_laws=0
    for lc_f in README.md TESTING.md docs/reference/api.md \
                docs/reference/testing.md docs/reference/glossary.md \
                docs/concepts/state/architecture.md; do
        while IFS=: read -r lc_ln lc_rest; do
            [ -z "$lc_ln" ] && continue
            lc_n="$(printf '%s' "$lc_rest" | grep -oE '[0-9]+(-law battery| laws, one per claim| of [0-9]+ laws)' | grep -oE '[0-9]+' | head -1)"
            if [ -n "$lc_n" ] && [ "$lc_n" != "$battery_laws" ]; then
                echo "check_doc_freshness: DRIFT — $lc_f:$lc_ln claims a $lc_n-law battery but tests/test_world.c has $battery_laws LAW( calls. Fix the doc (the battery is the reality)."
                fails=$((fails + 1))
            else
                lc_ok=$((lc_ok + 1))
            fi
        done < <(grep -nE '[0-9]+-law battery|[0-9]+ laws, one per claim|battery of [0-9]+ laws' "$root/$lc_f" 2>/dev/null || true)
    done

    # 8. Verification census pairing (ADR-0121): the charter's census
    #    rows must equal the artifacts' counts. The counts are written
    #    ONCE (the census); comments and workflow names point at it.
    #    Skipped when the charter or the artifacts are absent (the
    #    synthetic tree copies neither).
    local census_f="$root/docs/reference/testing.md" cf_row cf_n cf_v cf_ok=0
    if [ -f "$census_f" ] && [ -f "$root/tests/test_world.c" ] && \
       [ -f "$root/scripts/mutation_baseline.sh" ] && [ -f "$root/tests/fuzz_world.c" ] && \
       [ -f "$root/tests/coverage_floors.txt" ] && [ -f "$root/tests/fault_world.c" ]; then
        while IFS='|' read -r _ cf_row cf_v _rest; do
            cf_row="${cf_row# }"; cf_row="${cf_row% }"
            cf_v="${cf_v# }"; cf_v="${cf_v% }"
            case "$cf_row" in
              "Laws ("*)        cf_n="$(grep -c 'LAW("' "$root/tests/test_world.c")" ;;
              "Mutants ("*)     cf_n="$(grep -c '^  "M[0-9]' "$root/scripts/mutation_baseline.sh")" ;;
              "Campaign ops ("*) cf_n="$(grep -m1 -oE 'unsigned long long op = pick\(seed, [0-9]+\)' "$root/tests/fuzz_world.c" | grep -oE '[0-9]+' | tail -1)" ;;
              "Campaign invariants ("*) cf_n="$(grep -cE '^ \*   I[0-9]+ ' "$root/tests/fuzz_world.c")" ;;
              "Coverage floors ("*) cf_n="$(grep -v '^#' "$root/tests/coverage_floors.txt" | awk '{ s += $2 } END { print s + 0 }')" ;;
              "Fault laws ("*)    cf_n="$(grep -c 'LAW("' "$root/tests/fault_world.c")" ;;
              "Fault scenarios ("*) cf_n="$(grep -c '^        {"' "$root/tests/fault_world.c")" ;;
              *) continue ;;
            esac
            [ -z "$cf_n" ] && cf_n=missing
            if [ "$cf_v" != "$cf_n" ]; then
                echo "check_doc_freshness: DRIFT — docs/reference/testing.md's census says '$cf_row' = $cf_v but the artifact counts $cf_n. Fix the census (the artifact is the reality)."
                fails=$((fails + 1))
            else
                cf_ok=$((cf_ok + 1))
            fi
        done < <(grep -E '^\| (Laws|Mutants|Campaign ops|Campaign invariants|Coverage floors|Fault laws|Fault scenarios) \(' "$census_f")
    fi

    [ "$fails" -eq 0 ] && echo "check_doc_freshness: PASS — glossary==$HEADER_REL ($pv), status==version ($sv), law-count claims==battery ($battery_laws across $lc_ok claims), census rows paired ($cf_ok), ${#KERNEL_VOCAB_REQUIREMENTS[@]} kernel-vocab terms glossary'd, $cited cited ADRs all resolve, $enum_claims enum-claims across $enum_docs checked docs all resolve ($uni_n identifiers on the machine surface)."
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
    # Plant the violations in a temp copy; the gate must fire.
    # (The corpus-distribution violation retired with check 2 —
    # ADR-0098; five planted findings remain.)
    TMP="$(mktemp -d)"
    trap 'rm -rf "$TMP"' EXIT
    mkdir -p "$TMP/docs/reference" "$TMP/docs/decisions/accepted" \
             "$TMP/include/planex" "$TMP/src"
    # The full enum-claim definition surface, so check 4 behaves on the
    # planted copy exactly as it does on the real tree.
    cp "$REPO_ROOT"/include/planex/*.h "$TMP/include/planex/"
    cp "$REPO_ROOT/Makefile" "$REPO_ROOT/CMakeLists.txt" "$TMP/"
    cp "$REPO_ROOT"/src/*/*.c "$REPO_ROOT"/src/*.c "$TMP/src/" 2>/dev/null || true
    cp "$REPO_ROOT/docs/reference/glossary.md" "$TMP/docs/reference/glossary.md"
    # A pre-existing ADR dir content is irrelevant; citation target ADR-9999 does not exist.
    echo "## filler" > "$TMP/docs/decisions/accepted/ADR-0001-filler.md"

    # Violation 1: glossary version drift.
    sed -i 's/> \*\*Applies to\*\*: [0-9.]*/> **Applies to**: v0.0.1/' "$TMP/docs/reference/glossary.md"
    # Violation 2: cite a nonexistent ADR (in a checked doc).
    printf '\nSee [ADR-9999](never-proposed.md) for nothing.\n' >> "$TMP/docs/reference/glossary.md"
    # Violation 3: an unmarked phantom enum claim — the audit's own
    # drift class (PX_REL_BELOW never existed in px_rel_kind; the
    # planted line deliberately carries no enum-allow marker).
    printf '\nSee the `PX_REL_BELOW` relation kind — the planted drift the enum-claim check exists to catch.\n' \
        >> "$TMP/docs/reference/glossary.md"

    # Violation 4: remove a kernel-vocab glossary anchor (the audit's
    # own drift class — the kernel shipped, the glossary never caught up).
    sed -i '/<a id="fold"><\/a>/d' "$TMP/docs/reference/glossary.md"
    # Violation 5: header-status self-contradiction.
    sed -i 's/^ \* Status: v[0-9.]*/ * Status: v0.0.1/' "$TMP/$HEADER_REL"

    out="$(run_checks "$TMP")"
    rc=$?
    echo "$out"
    if [ "$rc" -ge 5 ]; then
        echo "OK: synthetic case correctly triggered the gate (expected >=5 findings, got $rc)."
        exit 0
    fi
    echo "check_doc_freshness: SYNTHETIC FAILURE — the gate did not catch all planted violations (got $rc of 5)."
    exit 1
    ;;
*)
    echo "usage: $0 [--check|--synthetic]" >&2
    exit 2
    ;;
esac
