#!/bin/bash
# scripts/mutation_baseline.sh — ADR-0061 Phase 2c, repointed at the
# Acta kernel by ADR-0098: the seven-mutation baseline on
# src/acta/core.c. Each mutant is a one-line operator substitution;
# the 90-law battery (make test_acta) must KILL it (nonzero exit or
# a failed law line). A survivor is registered, not hidden — printed
# and counted in the summary.
#
# (The v0.10 baseline mutated src/act/tape_kernel.c and killed
# mutants with the 108-law tape battery; both the file and the
# battery retired with the legacy line — the operators and the
# discipline are the constants, the target moved with the kernel.)
#
# Mutation operators (classic, one line each):
#   M1 operator replace  undo's cursor--  -> cursor++
#   M2 boundary flip     redo guard >=    -> >
#   M3 constant offset   the tick (+1)    -> +2
#   M4 guard neutered    the machine-fold match -> if (0)
#   M5 dropped clamp     the tail truncation (a->n = a->cursor) dropped
#
# Usage: scripts/mutation_baseline.sh [--report]
# Exit:   0 all five killed; 1 any survivor (registered in output);
#         the run always restores the pristine source.
set -uo pipefail
REPO_ROOT="$(git rev-parse --show-toplevel 2>/dev/null || pwd)"
cd "$REPO_ROOT"

MODE="${1:---check}"
SRC=src/acta/core.c
BACKUP=/tmp/acta_core.mutbak

# The seven mutants: each "name|sed-script" pair. Patterns are unique
# substrings of the target line in the pristine source. M6 joined at
# ADR-0100 (the compaction leg): the confirmed-present precondition
# neutered — killed by battery law L2.20. M7 joined at ADR-0103 (the
# restore leg): the ledger's text-invariant guard neutered — killed
# by battery law L2.36 (the '|'-in-kind refusal).
MUTANTS=(
  "M1 operator-replace (undo cursor-- -> cursor++)|s/a->cursor--;/a->cursor++;/"
  "M2 boundary-flip (redo guard >= -> >)|s/if (!a || a->cursor >= a->n) return 0;/if (!a || a->cursor > a->n) return 0;/"
  "M3 constant-offset (the tick +1 -> +2)|s/r->pub.seq = (acta_seq)a->n + 1;/r->pub.seq = (acta_seq)a->n + 2;/"
  "M4 guard-neutered (machine-fold match -> if (0))|s/if (e->meta.machine \&\& strcmp(e->meta.machine, name) == 0)/if (0)/"
  "M5 dropped-clamp (tail truncation dropped)|s/a->n = a->cursor;/\/* mutant M5: truncation dropped *\//"
  "M6 guard-neutered (compact confirmed-present -> if (0))|s/if (a->cursor != a->n) return -1;/if (0) return -1;/"
  "M7 guard-neutered (ADR-0103 reserved-char guard, pipe arm -> 0)|s/strchr(kind, '|') || /0 || /"
)

# Sanity: the pristine battery must be green BEFORE we mutate.
cp "$SRC" "$BACKUP"
if ! make test_acta >/dev/null 2>&1; then
    echo "mutation_baseline: FATAL — pristine battery already red; aborting (source untouched)"
    cp "$BACKUP" "$SRC"; exit 2
fi

killed=0; survived=0; results=()

for spec in "${MUTANTS[@]}"; do
  name="${spec%%|*}"; script="${spec#*|}"
  cp "$BACKUP" "$SRC"                      # always start pristine
  if ! sed -i "$script" "$SRC"; then
    results+=("SKIP  $name (sed failed)"); cp "$BACKUP" "$SRC"; continue
  fi
  if cmp -s "$BACKUP" "$SRC"; then
    results+=("SKIP  $name (pattern not found — check drift)")
    cp "$BACKUP" "$SRC"; continue
  fi
  # kill check: rebuild + run the battery; ANY failure = killed
  if make test_acta >/dev/null 2>&1; then
    results+=("SURVIVED  $name  <-- KNOWN GAP: battery does not kill it")
    ((survived++))
  else
    results+=("KILLED    $name")
    ((killed++))
  fi
  cp "$BACKUP" "$SRC"
done

cmp -s "$BACKUP" "$SRC" || { echo "mutation_baseline: FATAL — source not restored"; exit 2; }
echo ""
for r in "${results[@]}"; do echo "$r"; done
echo ""
echo "mutation baseline: $killed killed / ${#MUTANTS[@]} mutants, $survived survived"

if [ "$MODE" = "--report" ]; then exit 0; fi
[ "$survived" -eq 0 ] || exit 1
exit 0
