# ADR-0090: The nightly fuzzing campaign, leg 1 — the text-visual stratum (fuzz_edit_visual), and the gate pairing that catches its own bugs

## Status

Proposed (v0.10.9)

## Context

ADR-0089 left an explicit template: "when a fuzzing campaign
lands, add has_fuzzing the same way." The nightly workflow has
reserved the slot since 2026-12-12 ("New slow gates (fuzzing
campaigns, extended sanitizer matrices, full-matrix builds) land
HERE, not in the push gate"), and L8's rewritten mitigation
(recorded the same day) names fuzzing as the honest residual:
"the nightly workflow reserves the slot … but no fuzzing campaign
has landed yet." This ADR lands it.

**Why the text-visual stratum is leg 1.** The surface choice
followed the attacker-reachability audit: `px_draw_caret` /
`px_draw_selection` / `px_draw_preedit` / `px_text_prefix_width`
(src/edit_visual.c) are the edit visual's entry points, and every
one takes raw UTF-8 bytes plus caller-controlled integers (byte
offsets, column numbers, colors). Pasted text IS attacker data —
the clipboard does not validate UTF-8, does not bound byte_len
to strlen, does not order from/to. The three draw functions
clamp, but a clamp that is ever wrong is an OOB write into the
framebuffer — exactly L8's class (C's manual bounds discipline).
The rejected first candidate, font_ttf.c, parses via FreeType:
fuzzing it would fuzz the external library, not this repo's
code. edit_visual.c is Planex-owned logic eating untrusted
bytes — the correct first surface. The harness uses
`px_font_default()` (the built-in 8x16 font), so the campaign is
dependency-free and deterministic.

**The dual-driver requirement.** A campaign that only runs under
libFuzzer is one compiler audit wide. The harness therefore has
two mains: the `LLVMFuzzerTestOneInput` entry (clang
-fsanitize=fuzzer,address,undefined — CI's campaign leg) and a
standalone bounded `main` (gcc, deterministic splitmix64 walk,
seed + iteration budget — the local and nightly leg). Both drive
the same `harness_one` core; the Makefile target builds the
standalone with ASan+UBSan.

## Decision

1. **tests/fuzz_edit_visual.c lands** — the dual-driver harness,
   four invariants per input:
   - I1 no-crash (ASan/UBSan the oracle: OOB, signed overflow in
     the width walks, UB — any of it aborts);
   - I2 clamp-consistency (offsets beyond the string clamp to
     [0,len]: K>=len equals the len result; negative equals 0;
     selection from/to is symmetric);
   - I3 monotone prefix (px_text_prefix_width(n) <= width(n+1) —
     widths are non-negative sums);
   - I4 determinism (the same input drawn twice yields identical
     framebuffer bytes — no hidden state in the visual layer).
   The seed corpus encodes the classes a random walk finds
   slowly: interior NULs, truncated multibyte, overlong
   sequences, CESU surrogate halves, 4-byte astral, C0 controls,
   combining marks, mixed-width runs.

2. **The nightly campaign leg** (nightly.yml, tenant 3):
   `make fuzz-edit-visual ITERS=100000` — bounded budget, fixed
   default seed, ASan+UBSan oracle. A crash or invariant failure
   is a RED nightly (a real finding, never a hung runner — the
   budget discipline the workflow header already mandates).

3. **The has_fuzzing pairing lands** (ADR-0089's template,
   instantiated): a "fuzzing is planned but not yet integrated
   into CI" claim anywhere in the checked docs is now a CI
   failure — the reality variable reads nightly.yml at scan
   time (grep 'fuzz'), the same self-enforcing shape as the
   static/sanitizer pairings.

4. **L8's residual narrows again**: the mitigation's "what
   remains honestly missing: fuzzing" sentence is rewritten to
   the new truth — the campaign exists (bounded, nightly, one
   stratum), the honest residual is now the campaign's SCOPE
   (one stratum of the text stack, not the whole API surface)
   and C's manual memory discipline itself.

5. **Version 0.10.9.**

## Alternatives Considered

1. **libFuzzer-only on CI.** Rejected: the sandbox and the
   local battery have no clang; a campaign unverifiable locally
   is unfalsifiable locally. The dual driver keeps every leg
   runnable everywhere gcc runs.
2. **Fuzz the tape kernel next (leg 2 candidate).** Deferred,
   not rejected: the kernel's input surface is the API (append/
   fold/compact sequences), which the 108-law battery already
   walks deterministically; the text-visual stratum eats raw
   bytes from outside the process boundary, which nothing
   walked. Attacker reachability orders the legs.
3. **Unbounded nightly fuzzing (run until timeout).** Rejected:
   the nightly header's own budget discipline — a hung runner
   is an outage, not a campaign. 100k bounded iterations with a
   fixed seed is reproducible and reportable.

## Consequences

- The nightly workflow's fuzzing slot has its first tenant; the
  header's reserved list is no longer an empty promise.
- The limitations gate's Pattern 3 now covers three capability
  pairings (static / sanitizers / fuzzing), each reading its
  workflow at scan time.
- L8's evaluator-facing text narrows to the true residual.
- The fuzz harness is NOT in tests/MANIFEST by design: the
  manifest is the per-push assertion battery; the campaign is a
  nightly trend. The manifest's one-rule discipline stays clean.

## Validation

- Local: `make fuzz-edit-visual` — 20k iterations green (default
  seed); 200k iterations green (seed 0xDEADBEEF); 100k green
  (seed 1). All under ASan+UBSan, four invariants per input.
- Harness compiles clean under `-Wall -Wextra -Werror`.
- Synthetic drills (the gate pairing): "Fuzzing is planned but
  not yet integrated into CI" planted → gate exit 1 with the
  line cited; removed → exit 0. A second drill (Sanitizers/static
  capitalized) also fires.
- The drills caught TWO real bugs in the pairing itself before
  it shipped: (a) the awk regex was case-sensitive — "Fuzzing"
  opening a sentence did not match /fuzz/; fixed by matching on
  the lowercased line. (b) an apostrophe in an awk comment
  ("leg's own bug") closed the single-quoted awk program early —
  bash syntax error; fixed. The synthetic drill is the pairing's
  own falsifiability leg, and it fired on its author the same
  way check 5 fired on cycle 13's cursor omission.

## Refutation Criteria

This decision is wrong if: the nightly 100k walk finds nothing
for a quarter while a real defect sits in the walked space (then
the invariant set is too weak — add invariants, not iterations);
or the campaign's fixed seed becomes a blind spot (then rotate
seeds nightly via $RANDOM-ish derivation, recorded in the run
log); or edit_visual's API changes shape (caret/selection/
preedit signatures) without the harness following in the same
commit (the Makefile target breaks loudly — that is the coupling
working, not failing).

## Regression Clause

A successor may add legs (the tape kernel, the solver) and
invariants, but must not remove the campaign from nightly.yml
without a successor ADR naming what replaced the coverage; must
not move the harness into tests/MANIFEST (the per-push battery
and the nightly campaign are different disciplines — collapsing
them makes pushes slow and nightlies shallow); and must not
weaken the has_fuzzing pairing while nightly.yml carries the
campaign.

## CAVEATS

Not claimed: whole-API fuzz coverage (one stratum — the text
visual — is leg 1; the campaign's scope is the honest residual
L8 now names); zero-defects (320k green iterations raise
confidence, they do not prove absence — the budget bounds the
search, it does not exhaust the space); no libFuzzer corpus
curation yet (the CI clang leg runs the same seeds; a
crash-corpus directory and minimization discipline is future
work when the first finding lands).

## Known issues

1. The standalone driver's input layout (mode byte + NUL-
   terminated string + i16 operands) is a hand-rolled format;
   libFuzzer feeds raw bytes which the parser walks by prefix.
   A malformed-input grammar change needs both drivers kept in
   sync (they share harness_one — the format parse lives there).
2. The I4 determinism check mallocs a framebuffer copy per
   iteration in mode 3 — fine at 100k scale, but a second
   determinism stratum should snapshot hashes instead of bytes.

## HISTORY

- 2026-12-18: proposed (the campaign landed with its gate
  pairing; the drills caught the pairing's own case-sensitivity
  and quoting bugs before shipping).

## References

- tests/fuzz_edit_visual.c — the dual-driver harness
- Makefile — the fuzz-edit-visual target (ASan+UBSan build)
- .github/workflows/nightly.yml — tenant 3, the bounded campaign
- scripts/check_limitations_freshness.sh — the has_fuzzing
  pairing (Pattern 3's third leg)
- docs/concepts/state/limitations.md — L8's narrowed residual
- ADR-0089 (proposed) — the template this ADR instantiates
- src/edit_visual.c — the fuzzed surface (its clamps and walks)

## Paradigm Check

### P1. No layer moved: a test harness, a Makefile target, a nightly step, a gate leg, a doc rewrite; src/ and API untouched.
### P2. No new platform escape: the harness is C17 + the public fb.h API; sanitizers are the standard toolchain.
### P3. Every rung identical: the standalone driver is deterministic (seed + budget); the same harness_one runs under both drivers.
### P4. The invariants each have a leg: I1-I4 asserted per input; the gate pairing has its synthetic drills (both fired — and caught two real gate bugs).
### P5. The trade-off is named: libFuzzer-only vs dual-driver (Alt 1); tape-kernel-first vs attacker-reachability (Alt 2); unbounded vs bounded (Alt 3).
### P6. Falsifiable: the refutation criteria name the weak-invariant test, the seed-rotation trigger, and the API-shape coupling.
### P7. Claims exactly what shipped: one stratum, 320k local iterations, two drills — CAVEATS names the scope boundary and the corpus-work deferral.
