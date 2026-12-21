#!/usr/bin/env bash
# relabel_planes.sh — ADR-0094 leg 1: swap each family file's
# #include to its plane header and rewrite the banner with its plane
# tag. Wide, shallow, comment-and-include-only: no code changes.
# The Python blocks take the filename from argv (heredocs are quoted,
# so no bash interpolation inside).
set -euo pipefail
cd "$(dirname "$0")/.."

plane1=(undo.c interaction.c)                 # Act: undo snapshots; interaction phase acts
plane2=(relation.c estimate.c closure.c)      # Meaning: graph, liveness, illocution
plane3=(feedback.c perception.c hit.c layout.c)  # Present: loop, caches, hit, layout

do_plane() { # $1 file, $2 plane-header, $3 plane tag lines, $4 extra include or "-"
  python3 - "$1" "$2" "$3" "$4" <<'PYEOF'
import sys
p, hdr, tag, extra = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
f = p.split('/')[-1]
t = open(p).read()
old_inc = '#include "surface_internal.h"'
assert old_inc in t, ('include', p)
t = t.replace(old_inc, f'#include "{hdr}"', 1)
old_banner = (
    f"/* {f} — split out of planex_surface.c\n"
    " * (ADR-0092, the bounded de-monolithization). The section banner\n"
    " * below is the monolith's own port-of-origin citation, carried\n"
    " * over verbatim. */"
)
assert old_banner in t, ('banner', p)
new_banner = (
    f"/* {f} — split out of planex_surface.c (ADR-0092); {tag}\n"
    " * (ADR-0094). The section banner below is the monolith's\n"
    " * port-of-origin citation, carried over verbatim. */"
)
t = t.replace(old_banner, new_banner, 1)
if extra != "-":
    # insert the junior-plane include right after the first include
    first = t.index('#include "')  # start of the swapped include line
    eol = t.index('\n', first)
    t = t[:eol+1] + extra + '\n' + t[eol+1:]
open(p, 'w').write(t)
PYEOF
}

ACT_TAG='PLANE 1 · ACT: this file owns intent → commitment'
MEAN_TAG='PLANE 2 · MEANING: this file owns acts → structure — pure folds, no clock, no I/O'
PRES_TAG='PLANE 3 · PRESENT: this file owns structure → pixels/input — derived, rebuildable, the only plane that talks to the OS'

for f in "${plane1[@]}"; do
  do_plane "src/$f" act_internal.h "$ACT_TAG" '#include "meaning_internal.h"  /* undo consults estimate liveness */'
done
for f in "${plane2[@]}"; do
  do_plane "src/$f" meaning_internal.h "$MEAN_TAG" -
done
for f in "${plane3[@]}"; do
  # hit.c additionally walks relation's afford edges (junior call)
  if [ "$f" = hit.c ]; then
    do_plane "src/$f" present_internal.h "$PRES_TAG" '#include "meaning_internal.h"  /* hit walks relation'"'"'s afford edges */'
  else
    do_plane "src/$f" present_internal.h "$PRES_TAG" -
  fi
done

echo "relabeled: plane1=[${plane1[*]}] plane2=[${plane2[*]}] plane3=[${plane3[*]}]"
