#!/bin/bash
# scripts/mutation_baseline.sh — ADR-0061 Phase 2c, repointed at the
# world kernel by ADR-0098; a PUSH-tier instrument since ADR-0121 (the
# whole baseline measures in seconds). Each mutant is a one-line
# operator substitution that names the line it mutates and the ADR
# that registered it; both batteries (make test_world, make
# fault_world) must KILL it
# (nonzero exit or a failed law). A survivor is registered, not
# hidden — printed and counted in the summary; an unproductive
# survivor is removed (docs/reference/testing.md, norm 3).
#
# The census (docs/reference/testing.md) pairs this script's mutant
# count with the charter; counts are never restated in comments here.
#
# (The v0.10 baseline mutated src/act/tape_kernel.c and killed
# mutants with the tape battery; both retired with the legacy line —
# the operators and the discipline are the constants, the target
# moved with the kernel.)
#
# Usage: scripts/mutation_baseline.sh [--report]
# Exit:   0 all killed; 1 any survivor (registered in output);
#         the run always restores the pristine sources.
set -uo pipefail
REPO_ROOT="$(git rev-parse --show-toplevel 2>/dev/null || pwd)"
cd "$REPO_ROOT"

MODE="${1:---check}"
BACKUP=/tmp/world_mutant.mutbak

# The mutants: each "name|file|sed-script" triple (the sed
# script may contain pipes — the split takes the first two fields,
# the script is everything after the second pipe). Patterns are
# unique substrings of the target line in the pristine source.
# M6 joined at ADR-0100 (the compaction leg): the confirmed-present
# precondition neutered — killed by battery law L2.20.
# M7 joined at ADR-0103 (the restore leg): the ledger's text-
# invariant guard neutered — killed by battery law L2.36 (the
# pipe-in-kind refusal).
# M8 joined at ADR-0104 (the closure-aware guard, protocol.c): the
# split-refusal dropped — killed by battery law L2.39 (a promise
# folding split would be accepted, the lifecycle torn).
# M9 joined at ADR-0105 (the adopt leg, protocol.c): the kind check
# neutered — killed by battery law L7.13 (adopting a count.inc act
# would succeed; any history would be a promise).
# M10 joined at ADR-0106 (the damage leg, present.c): the zero-extent
# guard neutered — killed by battery law L4.10 (a zero-extent rect
# would owe ink it cannot paint).
# M11 joined at ADR-0107 (the certified checkpoint, core.c): the
# certification's compare dropped — killed by battery law L2.45 (a
# session that moved past the fold would still claim certified).
# M12 joined at ADR-0108 (the cursor-scoped readout, present.c): the
# base lookup's cursor bound dropped — killed by battery law L4.14
# (after an undo, the readout would diff against the pre-undo build
# again — the build-pipeline metric the leg exists to retire).
# M13 joined at ADR-0110 (the frugal channel, raster.c): the subtree
# cull dropped — killed by battery law L5.22 (a region render that
# misses a subtree would still visit every node; walked is the
# culling law's observable).
# M14 joined at ADR-0110 (the damage region list, present.c): the
# cap dropped — killed by battery law L4.22 (twelve disjoint
# changes would stay twelve regions; a list that grows with the
# tree would be a second tree).
# M15 joined at ADR-0111 (the composite face, raster.c): the
# synthesis lookup neutered — killed by battery law L5.27 (the
# accented letters would render as nothing; the accent's ink is
# the law's metric).
MUTANTS=(
  "M1 operator-replace (undo cursor-- -> cursor++)|src/world/core.c|s/a->cursor--;/a->cursor++;/"
  "M2 boundary-flip (redo guard >= -> >)|src/world/core.c|s/if (!a \|\| a->cursor >= a->n) return 0;/if (!a \|\| a->cursor > a->n) return 0;/"
  "M3 constant-offset (the tick +1 -> +2)|src/world/core.c|s/r->pub.seq = (world_seq)a->n + 1;/r->pub.seq = (world_seq)a->n + 2;/"
  "M4 guard-neutered (machine-fold match -> if (0))|src/world/core.c|s/if (e->meta.machine \&\& strcmp(e->meta.machine, name) == 0)/if (0)/"
  "M5 dropped-clamp (tail truncation dropped)|src/world/core.c|s/a->n = a->cursor;/\/\* mutant M5: truncation dropped \*\//"
  "M6 guard-neutered (compact confirmed-present -> if (0))|src/world/core.c|s/if (a->cursor != a->n) return -1;/if (0) return -1;/"
  "M7 guard-neutered (ADR-0103 reserved-char guard, pipe arm -> 0)|src/world/core.c|s/strchr(kind, '|') || /0 || /"
  "M8 dropped-guard (ADR-0104 split-refusal dropped)|src/world/protocol.c|s/if (closure > floor) return false;/\/\* mutant M8: split-refusal dropped \*\//"
  "M9 guard-neutered (ADR-0105 adopt kind-check -> if (0))|src/world/protocol.c|s/strcmp(e->kind, \"protocol.open\") != 0/if (0)/"
  "M10 guard-neutered (ADR-0106 zero-extent damage guard -> if (0))|src/world/present.c|s/if (!(rw > 0.0) || !(rh > 0.0)) return;/if (0)/"
  "M11 compare-dropped (ADR-0107 certification -> unconditional true)|src/world/core.c|s/eq = strcmp(recorded, got) == 0;/eq = true; \/\* mutant M11 \/*\//"
  "M12 base-descoped (ADR-0108 cursor bound dropped -> any last table)|src/world/present.c|s/tab->seq <= (world_seq)a->cursor)/1)/"
  "M13 cull-dropped (ADR-0110 subtree cull -> if (0))|src/world/raster.c|s/if (subtree_misses(nd, r)) {/if (0) {/"
  "M14 cap-dropped (ADR-0110 region cap -> while (0))|src/world/present.c|s/while (\\*nr > WORLD_DAMAGE_MAX) {/while (0) {/"
  "M15 synth-neutered (ADR-0111 synthesis lookup -> if (0))|src/world/raster.c|s/base = synth_base(cp, &ov);/if (0) base = 0; else base = synth_base(cp, &ov);/"
  "M16 dropped-clock (ADR-0114 the value stamp frozen)|src/world/settle.c|s/d->vstamp++;/\/\* mutant M16: vstamp frozen \*\//"
  "M17 boundary-flip (ADR-0114 base validation != -> >=)|src/world/world.c|s/v.stamp != b.stamp/v.stamp >= b.stamp/"
  "M18 present-neutered (ADR-0117 the projection's fill dropped)|src/world/present.c|s/if (def \&\& def->present)/if (0)/"
  "M19 audit-neutered (ADR-0118 the consistency audit -> always 0)|src/world/present.c|s/return bad;/return 0;/"
  "M20 guard-neutered (ADR-0119 the turn arm of compaction -> if (0))|src/world/world.c|s/if (t->status != WORLD_TURN_OPEN \&\&/if (0) \&\&/"
  "M21 dieresis-back (ADR-0121 the dieresis returned to row 1)|src/world/raster.c|s/static const dot D_DIER\\[\\]   = {{0,2},{0,3},{0,5},{0,6},{-1,-1}};/static const dot D_DIER[]  = {{1,2},{1,3},{1,5},{1,6},{-1,-1}};/"
  "M22 type-constant (ADR-0121 world_type always answers rect)|src/world/world.c|s/return a->wscratch.type;/return \"rect\";/"
  "M23 erase-as-act (ADR-0121 a buffered erase buffered as an act)|src/world/world.c|s/ac->kind = TACT_ERASE;/ac->kind = TACT_ACT;/"
  "M24 provisional-affordances-read-the-visible (ADR-0121 world_turn_affordances reads the base)|src/world/world.c|s/if (world__prov(t->a, id, \&w) != 1) return 0;/if (world__at(t->a, id, (world_seq)t->a->cursor, \&w) != 1) return 0;/"
  "M25 cr-escapes-as-lf (ADR-0121 the serializer's CR arm)|src/world/present.c|s/case '\\\\r': world_buf_puts(b, \"\\\\\\\\r\");  break;/case '\\\\r': world_buf_puts(b, \"\\\\\\\\n\");  break;/"
  "M26 dieresis-dropped-on-E (ADR-0121 the entry the ledger found hidden)|src/world/raster.c|s/case 0xCB: \*ov=D_DIER;   return 'E';/case 0xCB: *ov=0;   return 'E';/"
  "M27 meta-dropped (ADR-0121 the public commit drops its typed header)|src/world/core.c|s/machine = meta->machine; on = meta->on;/machine = 0; on = 0;/"
  "M28 reader-has-ignores-absence (ADR-0121 world_read_has always true)|src/world/settle.c|s/p = (p == 1);/p = 1;/"
  "M29 vocab-append (ADR-0121 a redefinition does not replace)|src/world/world.c|s/a->types\[i\] = \*def;/if (0) a->types[i] = *def;/"
  "M30 checkpoint-rows-unsorted (ADR-0121 the machine rows lose their order)|src/world/core.c|s/return strcmp(((const cprow \*)pa)->name, ((const cprow \*)pb)->name);/return 0;/"
  "M31 heap-arm-bypassed (ADR-0121 a long closure payload stuffed into the stack buffer)|src/world/protocol.c|s/if (need > sizeof(stack)) {/if (need > sizeof(stack) + 10000) {/"
  "M32 bad-digit-reads-zero (ADR-0121 hexval's bad digit falls through)|src/world/raster.c|s/if (d\[i\] < 0) return fallback;/if (0) return fallback;/"
  "M33 bars-never-drawn (ADR-0121 the reduced rung's text bars)|src/world/raster.c|s/if (cells > 0) {/if (0) {/"
  # M34: RETIRED as unproductive (ADR-0121: the BMP header write's
  # per-call failure surfaces only at fclose, detectable by no battery
  # law — a change-detector test for it was refused). The number is
  # retired, not reused, so the visible gap M33 -> M35 is the record.
  "M35 commit-never-refuses (ADR-0122 the flush's refusal check -> continue)|src/world/world.c|s/        if (got != 0) continue;/        continue;/"
  "M36 refused-read-read-as-clean (ADR-0122 the validation ignores a refused read)|src/world/world.c|s/        if (pv == -2 || pb == -2) {/        if (0) {/"
  "M37 snapshot-swallows-refusal (ADR-0122 the snapshot drops a refused entry)|src/world/world.c|s/        if (apply_entry(e->kind, e->payload, \&arr\[k\], e->seq) != 0)/        if (0)/"
  "M38 partial-frame-committed (ADR-0122 a refused serializer commits its text)|src/world/present.c|s/    if (a->serialized.oom) { free(slots); free(new_rows); free(dmg); return 0; }/    if (0) { free(slots); free(new_rows); free(dmg); return 0; }/"
  "M39 compaction-proceeds-on-refused-segment (ADR-0122)|src/world/core.c|s/    if (seg.oom) { world_buf_free(\&seg); return -1; }/    if (0) { world_buf_free(\&seg); return -1; }/"
  "M40 record-whole-check-neutered (ADR-0122 the gate commits a refused copy)|src/world/core.c|s/    if (!r->pub.kind || !r->pub.payload ||/    if (0) ||/"
  "M41 lost-dep-reads-clean (ADR-0122 an unrecorded dependency is not seen as dirty)|src/world/settle.c|s/    if (d->dep_lost) return 1;/    if (0) return 1;/"
  "M42 refused-open-keeps-ghost (ADR-0122 a refused commit leaves the handle registered)|src/world/protocol.c|s/        a->protocols\[--a->nproto\] = NULL;/        ;/"
  "M44 state-vocabulary-open (ADR-0123 ANY flag becomes a state)|src/world/semantics.c|s/            if (strcmp(n->flag_keys\[i\], k_states\[k\].key) == 0) {/            if (1) {/"
  "M45 label-ignored (ADR-0123 the name falls to the text)|src/world/semantics.c|s/        want_name = label_of(n);/        want_name = NULL;/"
  "M46 changed-never-emitted (ADR-0123 the stream drops the changed)|src/world/present.c|s/            if (t_from->rows\[i\].sig != t_to->rows\[j\].sig) {/            if (0) {/"
  "M47 stage-appends (ADR-0124 a re-stage lands a second act)|src/world/world.c|s/    ac = turn_find_staged(t, id);/    ac = (tact *)0;/"
  "M48 scaled-edge-truncates (ADR-0125 the containment law loses its ceiling)|src/world/raster.c|s/    return iceil_pos(logical \* r->s);/    return (int)(logical * r->s);/"
  "M49 glyph-grid-unscaled (ADR-0125 the text cell stays 8x16 device)|src/world/raster.c|s/    x0 = sceil(r, (double)gx);/    x0 = gx;/"
  "M50 extend-dropped (ADR-0126 GB9 loses the x-Extend arm)|src/world/textpos.c|s/    if (p2 == GCB_EXTEND || p2 == GCB_ZWJ) return 0;/    if (p2 == GCB_ZWJ) return 0;/"
  "M51 hangul-V-joins-T-lost (ADR-0126 GB7 loses the T-on-the-right arm)|src/world/textpos.c|s/        (p2 == GCB_V || p2 == GCB_T))/        (p2 == GCB_V))/"
  "M52 conjunct-linker-dropped (ADR-0126 GB9c fires without a Linker in the run)|src/world/textpos.c|s/        if (saw_linker \&\& stopped_at) {/        if (stopped_at) {/"
  "M53 walk-early-return (ADR-0126 cluster_next stops at the first codepoint)|src/world/textpos.c|s/        if (gcb_boundary(utf8, len, q)) return q;/        return q;/"
  "M54 table-version-drifts (ADR-0126 the claim about the data stops matching it)|src/world/textpos_table.h|s/\"16.0.0\"/\"15.0.0\"/"
  "M55 alpha-coerced (ADR-0127 the blend ignores the engine's alpha)|src/world/raster.c|s/    if (a <= 0) return;/    a = 255;/"
  "M56 line-split-dropped (ADR-0127 the engine shapes the whole text as one run)|src/world/raster.c|s/while (p\[len\] \&\& p\[len\] != '\\\\n') len++;/while (p\[len\]) len++;/"
  "M57 detach-residue (ADR-0127 the detach leaves the engine attached)|src/world/raster.c|s/        r->eng = NULL;/        (void)0;/"
  "M58 pen-truncates (ADR-0127 the 26.6 pen advances whole pixels)|src/world/raster.c|s/            pen_x_26 += (long long)gl->adv_26_6;/            pen_x_26 += ((long long)gl->adv_26_6 >> 6) << 6;/"
  "M59 node-clip-dropped (ADR-0127 engine ink paints past the node's rect)|src/world/raster.c|s/    if (x1 > sceil(r, n->rx + n->rw)) x1 = sceil(r, n->rx + n->rw);/    (void)0;/"
  "M60 size-unscaled (ADR-0127 shape is handed the logical size)|src/world/raster.c|s/ \* (long long)r->snum//"
)

# Sanity: the pristine battery must be green BEFORE we mutate.
make test_world fault_world >/dev/null 2>&1 || {
    echo "mutation_baseline: FATAL — pristine batteries already red; aborting (sources untouched)"
    exit 2
}

killed=0; survived=0; results=()

for spec in "${MUTANTS[@]}"; do
  name="${spec%%|*}"
  rest="${spec#*|}"
  src="${rest%%|*}"
  script="${rest#*|}"
  bak="$BACKUP.$(echo "$src" | tr '/' '_')"
  cp "$src" "$bak"                        # the pristine copy
  if ! sed -i "$script" "$src"; then
    results+=("SKIP  $name (sed failed)"); cp "$bak" "$src"; continue
  fi
  if cmp -s "$bak" "$src"; then
    results+=("SKIP  $name (pattern not found — check drift)")
    cp "$bak" "$src"; continue
  fi
  # kill check: rebuild + run BOTH batteries (the law battery and the
  # fault battery: an OOM-discipline mutant dies only under injected
  # failures); ANY failure = killed
  if make test_world fault_world >/dev/null 2>&1; then
    results+=("SURVIVED  $name  <-- KNOWN GAP: battery does not kill it")
    ((survived++))
  else
    results+=("KILLED    $name")
    ((killed++))
  fi
  cp "$bak" "$src"
done

# the sources are restored; rebuild so the BINARIES match them (a
# header mutant's object rides otherwise — the L5.69 scar: the
# version-pin law caught exactly that, and the Makefile's missing
# .d include was the defect underneath)
make test_world fault_world >/dev/null 2>&1

echo ""
for r in "${results[@]}"; do echo "$r"; done
echo ""
echo "mutation baseline: $killed killed / ${#MUTANTS[@]} mutants, $survived survived"

if [ "$MODE" = "--report" ]; then exit 0; fi
[ "$survived" -eq 0 ] || exit 1
exit 0
