<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0111: The composite face — UTF-8 in, Latin-1 synthesized

## Status

Proposed (2026-12-28)

## Context

The limitations ledger's A2 row: "One 8x16 bitmap face, ASCII 32–126. No shaping, no IME, no fallback fonts; bytes outside the range advance the cursor and draw nothing." The face was a byte walker: a two-byte UTF-8 character consumed 16 pixels of layout and painted nothing, and every non-ASCII letter — including the ones a 1970s console font could compose (é = e + ´) — rendered as blank.

The full shaping leg (HarfBuzz/FriBidi, real fonts, complex scripts) stays registered against the archive tag — it is a platform-integration leg, not a kernel leg. But between "ASCII only" and "full shaping" there is a step this kernel owes on its own terms: **reading UTF-8 correctly** (one codepoint, one cell — the byte-doubling was a bug in everything but name) and **synthesizing the Latin-1 supplement** from the glyphs the face already has. The accented letters of French, German, Spanish, Portuguese, Italian, the Nordic languages — the entire U+00C0–U+00FF block except its irregulars — are a base ASCII glyph plus a diacritic mark. The synthesis is compositional by the same law as everything else in this kernel: the parts are already in the ledger of glyphs; the composition adds one overlay, drawn at a fixed position, deterministically.

The lineage is the oldest text-rendering tradition there is: the composing of accented glyphs from base + diacritic, from hot-metal type's preassembled sorts to TeX's accent macros (`\\'e` — Knuth, *The TeXbook*, 1984: the accent is a separate glyph positioned over the base by rule, exactly the composite approach; the difference is only that TeX's rules are metrics-aware and ours are cell-fixed).

## Decision

1. **The face reads UTF-8** (`raster.c`'s `utf8_next`): a proper decoder — ASCII, 2/3/4-byte sequences, overlong/truncated/lone-continination refused. Every CODEPOINT advances exactly one 8px cell (the byte-doubling retires). Invalid sequences degrade honestly: one cell, no ink, and the pointer advances ONE byte — the walk always terminates (the termination clause is structural, not accidental; see HISTORY).

2. **The Latin-1 synthesis** (`synth_base`): U+00C0–U+00FF maps to base ASCII glyph + diacritic overlay — the A/C/E/I/N/O/U/Y families with grave, acute, circumflex, dieresis, tilde, ring (Å), slash (Ø), and cedilla (Ç/ç, drawn below the baseline). The overlays are fixed pixel lists in the cell's top rows (cedilla at rows 13–15; the slash a diagonal stroke OR-inked over the O). The synthesis is structural, not typographic: the mark is present, the kerning is not refined — the honest v1.

3. **The irregulars refuse honestly**: the math signs (× U+00D7, ÷ U+00F7) and the standalone letters (Æ Ð Þ æ ß ð þ) have no ASCII composition — they draw nothing and advance one cell, like every other unsupported codepoint. Nothing is approximated: ß is not "B", Æ is not "A" — a blank cell is more honest than a wrong letter.

4. **The REDUCED rung follows** (`draw_text_bars` shares the decoder): the placeholder bar counts codepoints, not bytes — a degraded frame's layout matches the full frame's layout (the same cells, the same line breaks).

5. **The fuzz vocabulary grows UTF-8 text** (synthesized accents, a standalone letter, invalid sequences in the TEXTS pool): the twin render (I7) holds the decoder and the synthesis to determinism under arbitrary interleavings.

6. **Version v0.18.1** (a patch — behavior only, no API change; ADR-0104's precedent). The battery grows from 139 to **144 laws** (L5.27–L5.31: the accent's ink over the plain base, one-cell-per-codepoint with the neighbor's position as the proof, the standalone refusal with the neighbors' positions, render determinism, the invalid-sequence degrade with no stall and no double-advance). The mutation baseline grows from 14 to **15** (M15 on raster.c: the synthesis lookup neutered, killed by L5.27). ASCII rendering is byte-identical to before — the tours' goldens do not move.

## Essence Check

### Q1. Which essence axis does this decision affect?

The presentation axis's text half: the face now reads the encoding the whole world writes (UTF-8 is not a feature, it is the alphabet's plumbing) and composes what its glyph ledger already holds. The declared-visuals law is unchanged — a node paints text iff it declared a rect and text; only the text's READING changed.

### Q2. Does it compress or increase human cognitive bandwidth?

Compressions: "ASCII 32–126" (a face most of the world's languages fall outside) becomes "UTF-8 in, Latin-1 synthesized" — the European apps render their own words; the layout bug (2-byte chars taking 16px) retires with it. The refusal vocabulary stays one rule: unsupported means one blank cell, never a wrong letter, never a stall.

### Q3. Is there a gap between the claim and the implementation?

The claim "one codepoint, one cell" is pinned by L5.28 (the neighbor's position proves the cursor advanced exactly one cell) and L5.31 (invalid sequences: no stall, no double-advance, the next codepoint renders where the cursor said). The synthesis is pinned by L5.27 (the accent's ink is measurable over the plain base's rows) and the refusal by L5.29. M15 pins that the lookup actually runs.

### Q4. What is the cost, and who can verify it?

One decoder (~40 lines) and one switch table (~60 cases) in raster.c; the overlay lists are constant data. The decode is one pass over bytes that already had to be walked. Anyone verifies with `make test_acta` (144 laws) and `make fuzz_acta` (the twin render holds UTF-8 text now).

### Q5. What are the counterexamples?

A caller who wants Greek, Cyrillic, Arabic, CJK: refused honestly — those need real glyph coverage (a second font) or shaping (the registered leg); the decoder handles their UTF-8 correctly (one cell each) but paints nothing. A caller who wants kerned, metrics-aware accents: refused — the overlay is cell-fixed; TeX's accent rules are the registered ideal, not v1's.

## Verification

- `make test_acta` — 144/144 laws (the five new: L5.27–L5.31).
- `scripts/mutation_baseline.sh` — 15/15 killed (M15 new).
- `make fuzz_acta` — 20,000 iterations, all invariants held (the TEXTS pool now carries UTF-8 strings).
- `make check-examples` — both tours golden (ASCII rendering is byte-identical; the goldens do not move).
- clang-tidy (curated set) on raster.c: clean (only the pre-existing signed-bitwise family).
- All gates green; cmake track green.

## Consequences

### Positive

- The byte-doubling layout bug retires (a 2-byte char takes 8px, not 16).
- The Latin-1 European languages render from the glyphs the face already owns — no new font data, one overlay rule.
- The refusal is principled and testable: unsupported = one blank cell, never a wrong letter.

### Negative

- The synthesis is cell-fixed: an accent over a capital may crowd the glyph's top rows (the honest v1 aesthetics, registered in the header).
- Æ ß ð þ Ð Þ stay blank — apps that need them wait for the shaping leg.

### Neutral but real

- The decoder accepts 4-byte sequences (astral plane) but paints nothing for them — one cell each, the same refusal rule.

## Known issues

- **Issue**: no Greek/Cyrillic/CJK coverage; no shaping (Arabic joining, Indic reordering); no IME; no fallback fonts. **Why accepted**: those are the shaping leg's questions, registered against the archive tag (font_ttf.c, font_shaping.c); this leg's scope is the encoding fix plus what the existing glyph ledger composes. **Tracking**: the A2 row narrows, not closes.

## Alternatives Considered

### Bake precomposed accented glyphs into the font (extend k_font8x16 to 256 entries)

What: hand-author 27+ new 8x16 glyphs. Why rejected: 27 glyphs x 16 bytes of hand-drawn bitmap data is 27 chances for aesthetic drift and a much bigger diff; the composition is one rule over existing data, reviewable in one read. (The archive's font.c never had them either — there is nothing to port.)

### Port the shaping stack now (HarfBuzz/FriBidi from the archive)

What: full shaping, real fonts. Why rejected: the shaping leg is a platform integration (optional dependencies, pkg-config, the FreeType precedent) with its own verification story; bundling it would make this ADR unfalsifiable in the kernel's own battery. The encoding fix should not wait on it.

### Render invalid bytes as a replacement box (U+FFFD style)

What: a visible "tofu" box for invalid sequences. Why rejected: the declared-visuals law says the face paints what it can render, honestly; a box ASSERTS a glyph exists. The blank cell + one-cell advance is the same rule the rest of the unsupported range follows — one refusal vocabulary, not two.

## Refutation Criteria

This decision is wrong if: (1) any valid UTF-8 string renders non-deterministically (L5.30); (2) an invalid sequence stalls or double-advances the walk (L5.31 — the termination clause is structural); (3) a synthesized letter's accent is invisible (L5.27 — the overlay OR-inks); (4) ASCII rendering changed by one pixel (the tours' goldens — the generalization must be invisible there); (5) M15 survives.

## Regression Clause

If this leg is reverted, the face returns to the byte walker (ASCII 32–126, one cell per BYTE — the doubling returns), the L5.27–L5.31 laws retire, and the A2 row re-widens to "ASCII 32–126". The fuzz TEXTS keep their UTF-8 strings (they exercise the refusal path either way).

## Paradigm Check

### P1. What problem does the system solve?

The coupling through confirmed history — whose text channel now reads the world's standard encoding and composes its European vocabulary from the parts it already owns, instead of silently mis-laying every non-ASCII word.

### P2. What are the system's boundaries?

The face synthesizes exactly the Latin-1 compositional block; everything else is one blank cell per codepoint. The shaping stack (real fonts, complex scripts, IME) is outside — registered, not hidden.

### P3. What are the system's primary abstractions?

The declared visuals, the glyph cell — plus the COMPOSITION: base glyph + diacritic overlay, one rule, deterministic, honest about what it cannot compose.

### P4. What is persistent, what is transient?

The synthesis table is constant data; the decode is a pure function of the bytes; nothing caches (two renders are pixel-identical — L5.30).

### P5. Who may change what? (the permission model)

Only raster.c owns the decoder and the table (the face's law); the text itself rides the node (declared) and the payload (verbatim bytes — the ledger never re-encodes).

### P6. How does the system perceive itself?

The channel now reads text as CODEPOINTS, not bytes — the same text the app declared, interpreted by the standard the app wrote it in.

### P7. Through what channel does a human perceive change?

The same 8x16 face, now accented: café renders as café, naïve as naïve — and the words of most European languages stop falling off the face.

## CAVEATS

- The accents are cell-fixed (no metrics): capitals may crowd. Aesthetics v1.
- Æ ß ð þ Ð Þ × ÷ render blank (no honest composition). Do not use them as test fixtures expecting ink.
- The decoder refuses overlong encodings (returns no codepoint) — deliberately strict, per the UTF-8 specification's security considerations.

## HISTORY

- 2026-12-28: the first draft's `utf8_next` returned -1 from every invalid path WITHOUT advancing the pointer — a lone continuation byte or a truncated sequence hung the render walk forever. The battery's own timeout caught it (L5.31's session never returned). The fix makes the one-byte advance STRUCTURAL (every `bad` path funnels through one advance-and-report exit); the ADR's Decision 1 states the termination clause explicitly. Lesson: an honest-degrade path that cannot make progress is not a degrade, it is a hang.

## References

- ADR-0099 (the pixel channel — the face's declared-visuals law)
- ADR-0110 (the ladder — the REDUCED bar shares the decoder)
- Knuth, *The TeXbook*, 1984 (accents as positioned overlays — the composition's lineage)
- The limitations ledger's A2 row (the gap this leg narrows)
- The archive tag's font_ttf.c / font_shaping.c (the shaping leg's registered material)
