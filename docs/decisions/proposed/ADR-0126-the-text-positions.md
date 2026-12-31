<!--
freshness: { owner: "oldaying", reviewed: "2026-12-31" }
-->

# ADR-0126: The text positions — the grapheme cluster as the kernel's canonical text unit

## Status

Proposed (2026-12-31)

## Context

The instrument redesign's leg C: the kernel owns text POSITIONS, the glyph shapes stay an injected consumer contract. The survey's evidence (every quote grepped from a saved primary — Chromium's and Blink's SegmentationPolicy on top of `base::i18n` grapheme walks; Flutter's `CharacterRange`/`TextPosition` over grapheme clusters; Cocoa's `NSString` grapheme-cluster `rangeOfCompositions`; Java's `BreakIterator.getCharacterInstance`; ICU's `ubrk`/`u_str` grapheme API) agrees on one claim everywhere: the caret, the selection, and the input method's composing region move by the USER-PERCEIVED character — the extended grapheme cluster of UAX #29 — not by codepoint. Every one of those systems derives its boundary rules from the same annex. None of them gives the kernel the answer; each app re-derives agreement between its text store, its caret, and its IME.

The kernel/consumer split gives the same answer the redesign did: does the mechanism need cross-channel consistency? YES — the pixel channel, the semantics channel (ADR-0123's names and text), and the composition (ADR-0124's preedit and composing region) must all agree on where the boundaries are, or they drift apart silently. That is the kernel's own question (the same three-questions rule that keeps the frame in the kernel). Does it need external bytes? The PROPERTY DATA does (the Unicode UCD), and data is not mechanism: the table is GENERATED from committed sources with provenance, stamped with its version, and refreshed by a deliberate commit. The SHAPING half (fonts, glyphs, metrics) needs external bytes the kernel does not owe — the engine contract is the next leg, and A14 registers it.

One surprise the survey could not have predicted, and the conformance target caught on the first run: **Unicode 16.0.0 changed the rules themselves.** The classic GB7/GB8 the first draft implemented answered 14 official test lines wrong — all Hangul, all aksara. The fixture's own pair matrix (reverse-engineered line by line) said GB7's shape is now `(LV|V) × (V|T)` — V joins T and LV joins T, where the classic rules broke both — and a NEW rule GB9c exists for the Devanagari-style conjunct, its lookback walking Extend/Linker runs through an InCB property the UCD 16.0.0 does not even publish as data (it is derived, per UAX #44's recipe, from Scripts, IndicSyllabicCategory and combining classes). The verbatim rules were then confirmed in tr29-45: the reverse-engineering and the annex agree exactly. An implementation written from memory — or from a secondary source's summary of "UAX #29" without a version — would have shipped wrong Hangul and no conjuncts. The instrument caught it before any consumer could.

## Decision

1. **The text positions land as law 5's text half** ([src/world/textpos.c](../../../src/world/textpos.c), the kernel's tenth source file). Four pure functions on the public face: `world_text_cluster_next(utf8, len, pos)`, `world_text_cluster_prev`, `world_text_is_boundary`, and `world_text_unicode_version`. The address is the UTF-8 BYTE OFFSET; the unit is the extended grapheme cluster. No world, no allocation, no state — the functions read the bytes and answer, so every channel that can see the same bytes gets the same boundaries.

2. **The conformance target is the official test file itself.** `tests/fixtures/GraphemeBreakTest.txt` (Unicode 16.0.0) is the battery's oracle: L5.61 checks every mark of every line (1093 lines, 3867 positions) against `world_text_is_boundary`, L5.62 and L5.63 check that the forward and backward walks visit EXACTLY the ÷ positions. The Hangul matrix, the RI parity, the emoji ZWJ chain, and GB9c's conjunct are all exercised by the file's own lines — a rule regression anywhere fails a named law, not a coverage hunch.

3. **The property data is generated with provenance, and its version is pinned by law.** `scripts/gen_textpos_table.py` reads the committed UCD sources (GraphemeBreakProperty, emoji-data, Scripts, IndicSyllabicCategory, DerivedCombiningClass — all at tests/fixtures/) and emits the pair-rule table plus the DERIVED InCB values (Consonant/Linker/Extend) exactly per UAX #44's recipe, because 16.0.0 ships no InCB data file. `world_text_unicode_version()` answers the table's stamp and L5.69 pins it against the fixture's own header: a Unicode refresh is a deliberate, visible commit, never silent drift.

4. **The invalid bytes degrade honestly** — one byte, one cluster, never a stall (the same law the raster's own decoder obeys, and the decoder is now ONE: the raster's private copy moved house into `world__utf8_next`, so the grid and the positions read the same bytes the same way; the byte-for-byte equivalence is proven by the goldens not moving). The positions' half decodes through a bounded 4-byte window — a length is a length, not a promise of a terminator.

5. **Eleven battery laws** (L5.61–L5.71): the conformance trio, the ends (GB1/GB2), the codepoint-split (a position that splits a UTF-8 sequence is never a boundary), the Hangul pair matrix as its own regression pin, the conjunct law (a Linker between consonants joins; without a consonant before it it breaks; a non-linker Extend does NOT conjunct), the invalid-byte degrade, the degenerate contracts (NULL, pos > len, the clamp), the composed walk (one string through every rule family, the chain hand-computed), and the version pin. **Five mutants** (M50–M54: GB9's Extend arm, GB7's T arm, GB9c's linker, the walk's early return, the version claim) — 52/52 killed. The campaign's op 23 walks PRNG bytes (invalid UTF-8 included) and the twins' own presented text under invariant I15. The fault battery gains NOTHING — the positions allocate nothing; an invented allocation-failure arm would be the mechanism the gate refuses.

6. **The census rows move, machine-paired** (check 8): Laws 280 → **291**, Mutants 47 → **52**, invariants 14 → **15**, floors 14 → **16** (textpos.c's two walk-loop guards), Public functions 100 → **104**. Version **v0.24.0** (a new API group — the minor bump).

## Essence Check

### Q1. Which essence axis does this decision affect?

The presentation axis (L5), text half: the positions are the third channel answering from the frame's own bytes (pixels, semantics, and now the boundaries every caret and IME must share). The conversation axis benefits immediately: ADR-0124's composing region is bounded by THESE boundaries, and the staged write's field offsets can now be validated against cluster starts without a second grammar.

### Q2. Does it compress or increase human cognitive bandwidth?

Compression: one pure function family answers "where are the characters" for every channel — instead of each consumer re-deriving segmentation (and each drifting: the WebAIM-style result of hand-rolled boundaries is a caret that splits what a screen reader reads as one letter). The Unicode rule changes are absorbed ONCE, in the kernel, with a conformance law — not per app, per version.

### Q3. Is there a gap between the claim and the implementation?

The positions half is pinned law by law, against the official file. The residual is the engine half (A14): no injected shaping contract yet, so the raster's grid still advances one cell per CODEPOINT while the positions move by cluster — the honest v1 mismatch, stated, not hidden. And the property data is Unicode 16.0.0's: a future refresh moves the version pin deliberately.

### Q4. What is the cost, and who can verify it?

One generated table (~1500 ranges, one binary search per codepoint) and a few hundred bytes of rules — no allocation, no entry, nothing per-frame. Anyone verifies with `make test_world`: the conformance law prints nothing when green and the official file's own lines when red; a new Unicode release is one `gen_textpos_table.py` run plus a law-visible version change.

### Q5. What are the counterexamples?

A script that genuinely needs codepoint addressing (an editor's byte-level ops, a diff engine) would find the cluster unit wrong — the answer is to call the codepoint-decoder API the same file now owns, not to re-derive segmentation. A cluster that must split for rendering (an emojiZWJ sequence a font cannot compose) is a SHAPING question, not a positions question — the engine leg's, and A14's. Both would fail loudly (the rendering would disagree with the caret), not silently.

The figurehead: Mark Davis and Asmus Freytag — UAX #29's own editors, the tradition the rules come from; the annex is the primary source this leg quotes verbatim and conforms to. Knuth (The TeXbook, 1984) joins by the same right he joined ADR-0111: typography's own discipline — the position model measured in the units the reader perceives, the way TeX's boxes measure in the units the printer sets.

## Verification

- `make test_world` — **291/291 laws** (eleven new: L5.61–L5.71).
- Conformance (L5.61–L5.63): **1093 lines / 3867 marks** of the official GraphemeBreakTest-16.0.0.txt, zero mismatches; the forward and backward chains land on exactly the ÷ positions.
- `scripts/mutation_baseline.sh` — **52/52 killed** (M50–M54 new; the baseline now rebuilds after its own last restore — the stale-object trap is closed at both ends).
- `make fault_world` — **788/788 law evaluations over 584 runs**, both modes; unchanged by this leg (the positions allocate nothing).
- `make fuzz_world` — 20,000 iterations, all fifteen invariants held (I15 new: the walks on PRNG bytes and the twins' presented text).
- `make check-coverage` — PASS; ten kernel sources; textpos.c's two walk-loop guards registered as floors with their reason.
- `make check-examples` — all four stdout tours PASS — the decoder consolidation moved not one golden byte.
- ASan+UBSan: battery, fault battery, campaign — clean.
- All gates green (build-sync at ten sources, docs incl. the census's moved rows, essence — the Davis/Freytag lineage admitted with its precedent, deprecation, compression, links, sections, lifecycle, adoption, freshness — the API reference names all four new declarations).

## Consequences

### Positive

- The kernel's oldest missing half (text positions were the survey's "biggest leg") lands as one pure function family with the strongest verification the house has: conformance to the official corpus.
- Every channel that reads text now shares ONE decoder and ONE boundary rule — the drift class (caret splitting what the screen reader calls one character) is structurally closed.
- The Unicode 16.0 rule changes were caught, implemented, and pinned before any consumer existed to inherit them.

### Negative

- ~1500 generated table ranges in the tree (provenance-backed, regenerated by script — the cost of owning the data rather than the mistake of typing it).
- Four more public declarations to keep paired with the API reference (104, machine-checked).
- A Unicode refresh now touches a version-pinned law — deliberately visible, but a real maintenance event.

### Neutral but real

- The InCB values are derived per UAX #44's RECIPE, not read from a UCD file (16.0.0 has none); if a later Unicode publishes the file, the generator's input changes shape — the fixture set is the record.
- The raster's per-codepoint grid and the cluster positions coexist until the engine leg — the mismatch is A14's, stated here.

## Known issues

- **Issue**: the shaping engine does not exist; the raster advances one cell per codepoint. **Why accepted**: A14 registers the engine leg (the injected contract, the glyph cache, the built-in face as fallback); the positions are what the kernel owns.
- **Issue**: the property data is 16.0.0; newer Unicode releases change rules again (they did once already). **Why accepted**: the version pin (L5.69) makes the refresh a deliberate commit, and the conformance law re-targets the new fixture in the same change.
- **Issue**: the battery's fixture read needed a second path (the coverage union runs from build-cov). **Why accepted**: two honest entry points, one fixture — the alternative (copying the fixture into the build) would fork provenance.

## Alternatives Considered

### Consume an existing segmentation library (ICU)
What: link ICU's grapheme breaks. Why rejected: the kernel is zero-dependency by charter (C17 libc only); the position model is the kernel's own question, and the conformance target is public — the rules fit in one file with the official corpus as the judge.

### Pin an older Unicode (the classic GB6–GB999)
What: implement the rules as they stood through 15.1 (the version most secondary sources describe). Why rejected: the committed fixture IS 16.0.0 — the first draft of exactly this choice failed 14 official lines; the standard moved and the instrument follows the standard, not the memory of it.

### Codepoint positions (the raster's v1 discipline)
What: expose codepoint walks and let consumers cluster. Why rejected: the caret/IME discipline is the cross-channel consistency the kernel exists to own; deferring it to consumers re-creates the per-app drift the survey documented everywhere.

### A second table keyed by script
What: carry InCB as script-keyed data. Why rejected: UAX #44 derives it from three committed files by a published recipe; the generator implements the recipe and the fixtures are the record — closer to the primary source than a hand-keyed table would be.

## Refutation Criteria

This decision is wrong if: (a) any line of the official GraphemeBreakTest fails (the conformance law is the whole leg's falsifier — there is no softer test); (b) the twins ever answer differently on the same bytes (the positions would be nondeterministic — worse than wrong); (c) a walk stalls or lands mid-codepoint on ANY input (the degrade promise is broken); (d) a consumer proves it needs cluster boundaries the kernel cannot answer WITHOUT a second grammar (the positions' vocabulary would be too small).

## Regression Clause

If a successor reopens this decision, the invariants that survive: conformance to the official corpus at whatever Unicode version is pinned; the version pin as a deliberate commit; the pure-function shape (no allocation, no world); the one-decoder rule behind every text surface; the honest degrade for invalid bytes. What may be reopened: the table's encoding (two flat sorted ranges is an implementation), the derived-InCB inputs (if the UCD publishes the file), and the engine half (the whole of leg C's second half).

## Paradigm Check

### P1. What problem does the system solve?
The ledger that shows itself — now including the discipline of where a character begins, the answer every caret, selection and composition must share.

### P2. What are the system's boundaries?
The kernel stops at the boundary decision; the fonts, the shaping, the glyph ink are the engine consumer's (A14).

### P3. What are the system's primary abstractions?
Unchanged: the ledger, the fold, the frame. The positions are a pure function of bytes — the frame's text rides them.

### P4. What is persistent, what is transient?
The table is persistent (generated, version-stamped, deliberately refreshed); the answers are transient (pure calls, nothing stored).

### P5. Who may change what?
The kernel owns the rules and the data's version; a Unicode refresh is a commit by the owner; the consumer owns nothing here — it calls.

### P6. How does the system perceive itself?
The conformance law: the kernel's answer checked against the official corpus, line by line, every run — self-knowledge as a standing audit.

### P7. Through what channel does a human perceive change?
Through the caret and the selection that now move by what the reader perceives as one character — and through ADR-0124's composing region, bounded here.

## CAVEATS

- The table is Unicode 16.0.0's data under UAX #29 revision 45's rules; both are claims the version pin and the fixture make together. A refresh that changes rules again (16.0 changed them once) moves laws visibly — by design.
- The InCB derivation implements tr44-33's recipe verbatim; where the recipe's set-expression formatting was ambiguous in rendering, the fixture's own [9.3] lines arbitrate the reading — the corpus is the normative tiebreaker, as the standard itself says of mismatches.
- The battery reads the fixture from the repo root or the coverage union's directory (two entry points, one file); a third build context would need a third path — the fixture is the record, not a build artifact.
- The raster's grid is still one cell per CODEPOINT until the engine leg; the positions are ahead of the ink, and A14 says so.

## HISTORY

- 2026-12-31: Proposed and landed in one batch (the text positions; v0.24.0). The instrument's scars, five: (1) the first generator emitted no closing brace — the table would not compile; (2) the first draft implemented the CLASSIC GB7/GB8 — 14 official lines failed, all Hangul and aksara, because Unicode 16.0 reshaped GB7 to `(LV|V) × (V|T)` and added GB9c; the pair matrix was reverse-engineered from the fixture's lines (25 cells, rule annotations and all) and confirmed verbatim against tr29-45 only after the fixture had already arbitrated; (3) the first regenerated table grouped ranges by PROPERTY — the binary search needs codepoint order; 627 conformance marks failed until the table was sorted flat; (4) the InCB derivation first answered empty (Scripts.txt carries full names; the recipe's set uses short codes — S read as Beng/Deva/Gujr/Mlym/Orya/Telu); (5) the biggest scar is not this leg's: L5.69's version pin failed after the mutation baseline restored the mutated header — because the Makefile's promised `.d` include was never written, so header edits did not rebuild their dependents at all, and the house rule "rm -rf build after touching world_internal.h" was that defect wearing folklore. The include is at the foot now, the baseline rebuilds after its own last restore, and the rule retires.

## References

- Code: [src/world/textpos.c](../../../src/world/textpos.c) (the boundary rules GB1–GB999, the bounded decoder window, the GB9c lookback); [src/world/textpos_table.h](../../../src/world/textpos_table.h) (the generated tables, the version stamp); [scripts/gen_textpos_table.py](../../../scripts/gen_textpos_table.py) (the generator, the UAX #44 recipe verbatim); [include/planex/world.h](../../../include/planex/world.h) (the four declarations); [tests/test_world.c](../../../tests/test_world.c) (L5.61–L5.71); [tests/fuzz_world.c](../../../tests/fuzz_world.c) (op 23, I15).
- The fixtures: [tests/fixtures/GraphemeBreakTest.txt](../../../tests/fixtures/GraphemeBreakTest.txt) (the conformance target), GraphemeBreakProperty.txt, emoji-data.txt, Scripts.txt, IndicSyllabicCategory.txt, DerivedCombiningClass.txt — the UCD 16.0.0 sources, committed for provenance.
- The tradition: M. Davis & A. Freytag (eds.), "Unicode Standard Annex #29: Unicode Text Segmentation", revision 45 (Unicode 16.0.0, 2024) — GB6/GB7/GB8/GB9c verbatim; "UAX #44: Unicode Character Database" (tr44-33) — the InCB derivation recipe; D. E. Knuth, The TeXbook, 1984 — typography's position discipline.
- The redesign: the 2026-12-31 from-zero instrument survey (Chromium's SegmentationPolicy; Flutter's CharacterRange; Cocoa's rangeOfCompositions; Java's BreakIterator; ICU's ubrk — every quote grepped from a saved primary in the workspace's instrument research).
