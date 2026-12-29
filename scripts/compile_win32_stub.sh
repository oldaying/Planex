#!/usr/bin/env bash
# compile_win32_stub.sh — LOCAL syntax check for the win32 window
# tour (ADR-0112): compile examples/world_window_win32.c against a
# minimal API stub (scripts/win32_stub/win32_stub.h) with the
# kernel's real objects. The stub is NOT functional (every API is
# a declaration); the check catches typos, wrong arities, and type
# mismatches BEFORE the CI round-trip. CI's windows runner (MSVC,
# /WX, the golden diff) is the leg's real verifier — this script
# is the pre-flight, not the proof.
#
# Usage: scripts/compile_win32_stub.sh   (exit 0 = compiles clean)
set -eu
REPO_ROOT="$(git rev-parse --show-toplevel 2>/dev/null || pwd)"
cd "$REPO_ROOT"

CC=${CC:-cc}
STUB=scripts/win32_stub/win32_stub.h

# the example includes <windows.h>; the stub masquerades as it via
# a temporary include dir (a symlink named windows.h -> the stub)
TMP=$(mktemp -d)
ln -s "$PWD/$STUB" "$TMP/windows.h"

# -fsyntax-only: no linking (the stub has no bodies), strict flags
$CC -std=c17 -Wall -Wextra -Wpedantic -Werror \
    -I"$TMP" -Iinclude \
    -fsyntax-only examples/world_window_win32.c
echo "compile_win32_stub: syntax/arity check clean (MSVC /WX is CI's to prove)"
rm -rf "$TMP"
