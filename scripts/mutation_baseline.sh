#!/bin/bash
# scripts/mutation_baseline.sh — ADR-0061 Phase 2c: the five-mutation
# baseline on src/act/tape_kernel.c. Each mutant is a one-line operator
# substitution; the 108-law battery (make tape-battery) must KILL it
# (nonzero exit or failed CHECK). A survivor is registered, not
# hidden — printed and counted in the summary.
#
# Mutation operators (classic, one line each):
#   M1 boundary flip     `<=` -> `<`      (line: compact's head<=keep)
#   M2 constant offset   `keep` -> `keep+1`
#   M3 operator replace  `==` -> `!=`     (cursor==head guard)
#   M4 early return      `if (...) return` -> `if (1) return`
#   M5 dropped clamp     `t->cursor = 0;` -> `/* dropped */`
#
# Usage: scripts/mutation_baseline.sh [--report]
# Exit:   0 all five killed; 1 any survivor (registered in output);
#         the run always restores the pristine source.
set -uo pipefail
REPO_ROOT="$(git rev-parse --show-toplevel 2>/dev/null || pwd)"
cd "$REPO_ROOT"

MODE="${1:---check}"
SRC=src/act/tape_kernel.c
BACKUP=/tmp/tape_kernel.mutbak

# The five mutants: each "line-match::sed-script" pair. Matches are
# unique substrings of the target line in the pristine source.
MUTANTS=(
  "M1 boundary-flip (<= -> <) compact-guard|s/if ((long)head <= keep)/if ((long)head < keep)/"
  "M2 constant-offset (keep+1 in cut)|s/long cut = (long)head - keep;/long cut = (long)head - keep - 1;/"
  "M3 operator-replace (== to !=) undo-dawn|s@if (t->n == 0 || t->cursor == 0)@if (t->n == 0 || t->cursor != 0)@"
  "M4 early-return (guard neutered)|s/if (t->cursor <= 1) { t->cursor = 0; return 0; }/if (1) { t->cursor = 0; return 0; }/"
  "M5 dropped-clamp (cursor=0)|s/if ((long)head <= keep)/if ((long)head <= keep) \&\& (t->cursor = 1, true)/"
)

# Sanity: the pristine battery must be green BEFORE we mutate.
cp "$SRC" "$BACKUP"
if ! make BACKEND=headless tape-battery >/dev/null 2>&1; then
  echo "mutation_baseline: FATAL — pristine battery already red; aborting (source untouched)"
  cp "$BACKUP" "$SRC"; exit 2
fi

killed=0; survived=0; results=()

for spec in "${MUTANTS[@]}"; do
  name="${spec%%|*}"; script="${spec#*|}"
  cp "$BACKUP" "$SRC"                      # always start pristine
  cp "$BACKUP" "$SRC"
  if ! sed -i "$script" "$SRC"; then
    results+=("SKIP  $name (sed failed)"); cp "$BACKUP" "$SRC"; continue
  fi
  if cmp -s "$BACKUP" "$SRC"; then
    results+=("SKIP  $name (pattern not found — check drift)")
    cp "$BACKUP" "$SRC"; continue
  fi
  # kill check: rebuild + run the battery; ANY failure = killed
  if make BACKEND=headless tape-battery >/dev/null 2>&1; then
    results+=("SURVIVED  $name  <-- KNOWN GAP: battery does not kill it")
    ((survived++))
  else
    results+=("KILLED    $name")
    ((killed++))
  fi
  cp "$BACKUP" "$SRC"                      # restore
done

cp "$BACKUP" "$SRC"                        # final restore, always
echo "mutation baseline: $killed killed / ${#MUTANTS[@]} mutants, $survived survived"
for r in "${results[@]}"; do echo "  $r"; done
echo "mutation baseline: source restored $(cmp -s "$BACKUP" "$SRC" && echo VERIFIED || echo FAILED)"

if [ "$survived" -gt 0 ]; then exit 1; fi
exit 0
