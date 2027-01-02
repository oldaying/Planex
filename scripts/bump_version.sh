#!/usr/bin/env bash
# scripts/bump_version.sh — move the tree's release and every stamp that
# claims it, together (ADR-0134).
#
# Usage: scripts/bump_version.sh patch|minor|major     (or: make bump LEVEL=patch)
#
# Rewrites, in place, from the triplet in include/planex/world.h:
#   - world.h: PLANEX_VERSION_MAJOR/MINOR/PATCH, PLANEX_VERSION, the
#     " * Status: vX.Y.Z" comment line;
#   - docs/reference/glossary.md: the "Applies to" stamp;
#   - the "Applies to" stamp line (within the first 12 lines) of every living
#     document in scripts/check_live_line.sh's stamped scope — so Rule 3 of
#     the live-line gate cannot find a half-moved set.
# It does NOT write what only the leg's author can: world.h's history
# paragraph, the changelog's new section and entry, the census pages. The
# script prints that reminder and lists what it moved.
# A document stamped with a release OTHER than the tree's old release is
# reported and left alone (it was already wrong; the gate will say so).
set -euo pipefail
REPO_ROOT="$(git rev-parse --show-toplevel 2>/dev/null || pwd)"
cd "$REPO_ROOT"
HEADER="include/planex/world.h"
LEVEL="${1:-}"
case "$LEVEL" in
    patch|minor|major) ;;
    *) echo "Usage: $0 patch|minor|major" >&2; exit 2 ;;
esac

old_triplet() { sed -n 's/^#define PLANEX_VERSION_\(MAJOR\|MINOR\|PATCH\) \(.*\)$/\2/p' "$HEADER" | tr '\n' ' ' | sed 's/ $//'; }
read -r MA MI PA <<<"$(old_triplet)"   # the here-string supplies the newline read() needs
case "$LEVEL" in
    major) MA=$((MA + 1)); MI=0; PA=0 ;;
    minor) MI=$((MI + 1)); PA=0 ;;
    patch) PA=$((PA + 1)) ;;
esac
OLD="$(sed -n 's/^#define PLANEX_VERSION "\(.*\)"$/\1/p' "$HEADER")"
NEW="$MA.$MI.$PA"
if [[ "$NEW" == "$OLD" ]]; then echo "bump_version: nothing to do ($OLD)" >&2; exit 1; fi

# ---- world.h
sed -i -E \
    -e "s/^#define PLANEX_VERSION_MAJOR .*/#define PLANEX_VERSION_MAJOR $MA/" \
    -e "s/^#define PLANEX_VERSION_MINOR .*/#define PLANEX_VERSION_MINOR $MI/" \
    -e "s/^#define PLANEX_VERSION_PATCH .*/#define PLANEX_VERSION_PATCH $PA/" \
    -e "s/^#define PLANEX_VERSION \".*\"/#define PLANEX_VERSION \"$NEW\"/" \
    -e "s/^ \* Status: v$OLD — / * Status: v$NEW — /" \
    "$HEADER"

# ---- the stamps: glossary + the live-line gate's stamped scope
moved=0; wrong=0
rebase_stamp() {        # $1 = file
    local f="$1" stamp
    if head -n 12 "$f" | grep -E "Applies to" | grep -q "v$OLD"; then
        awk -v old="v$OLD" -v new="v$NEW" 'NR <= 12 && /Applies to/ { gsub(old, new) } { print }' "$f" > "$f.bump.tmp" && mv "$f.bump.tmp" "$f"
        moved=$((moved + 1))
    elif head -n 12 "$f" | grep -E "Applies to" | grep -qE "v[0-9]+(\.[0-9]+)*"; then
        stamp="$(head -n 12 "$f" | grep -E "Applies to" | grep -oE "v[0-9]+(\.[0-9]+)*" | head -1)"
        if [[ "$stamp" != "v$NEW" ]]; then
            echo "bump_version: $f is stamped $stamp (neither v$OLD nor v$NEW) — left alone; the live-line gate will report it" >&2
            wrong=$((wrong + 1))
        fi
    fi
}
rebase_stamp docs/reference/glossary.md
for f in docs/README.md docs/faq.md docs/how-to/*.md docs/tutorials/*.md \
         docs/concepts/canonical/*.md docs/concepts/state/*.md \
         docs/reference/api.md docs/reference/testing.md; do
    [[ -f "$f" ]] && rebase_stamp "$f"
done

echo "bump_version: v$OLD -> v$NEW ($LEVEL); stamps moved in $moved file(s) (world.h, the glossary and the stamped scope); $wrong file(s) left as they were."
echo "bump_version: now write what only this leg can — world.h's history paragraph for v$NEW, the changelog's [NEW] section and entry, the census pages — then run make check-live-line and make check-docs."
