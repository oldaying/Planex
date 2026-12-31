<!--
freshness: { owner: "oldaying", reviewed: "2026-12-31" }
-->

# ADR-0127: The text engine contract — the shaping half, injected

## Status

Proposed (2026-12-31)

## Context

The instrument redesign's leg C said: the kernel owns text POSITIONS (landed, ADR-0126); the GLYPHS — what a character looks like, its advance, its ink — are a consumer's engine. The survey's evidence (every quote grepped from a saved primary): HarfBuzz's own scope statement draws the exact line this leg draws — shaping and rasterization in the engine, line breaking NOT ("HarfBuzz won't help you with line breaking, hyphenation, or justification"); FreeType rasterizes into caller-owned buffers at subpixel phases; Apple's Core Text and Microsoft's DirectWrite are platform libraries, not linkable kernel halves; every system that shipped a "good enough" built-in text renderer (from early Win32 GDI to every embedded GUI) ended up where the built-in 8x16 face is today — Latin-1 only, one size, CJK and Arabic and Devanagari invisible.

The kernel/consumer split questions answer themselves here: does the mechanism need external bytes? The glyphs do — fonts, shapers, hinting — and the kernel is zero-dependency by charter, so the bytes stay outside; what the kernel owes is the CONTRACT that carries them. Does it need cross-channel consistency? Yes — the pixel channel, the positions half, and the composition must agree on the text's geometry, which is why positions went kernel and glyphs ride the same raster that every channel reads. What the kernel must NOT do (the default-refuse gate): embed stb_truetype (no shaping, no hinting, self-declared "NO SECURITY GUARANTEE", and the font-parsing security surface moves INTO the kernel), embed FreeType+HarfBuzz (the zero-dependency charter ends, tens of thousands of lines), or push text to the consumer entirely (the pixel channel would stop agreeing with world_hit and the damage box — the design's refusal (3)).

## Decision

1. **`world_text_engine` is a contract the consumer fulfils** ([include/planex/world.h](../../../include/planex/world.h)): `font_for` (choose a font for the node's whole text; NULL = the built-in face's pixels for it), `shape` (shape ONE line run into `world_glyph`s — the kernel splits lines at LF; the run carries `consumed` so a run past the glyph cap shapes in calls and the pen carries), `metrics` (optional; the line height, default the size itself), `rasterize` (fill the glyph's a8 alpha box at its subpixel phase). All geometry is 26.6 DEVICE pixels; the size handed down is `(16 << 6) * num / den` — the cell height through the raster's own scale, integer floor, a law pins the exact value.

2. **The engine attaches to a caller-owned RASTER, never to the world** — `world_raster_set_engine(r, e)` / `world_raster_engine(r)`. Nothing in the world knows text is being shaped: a law pins the dump byte-identical with an engine attached (the determinism contract's extension). The engine never moves the walk, the cull, `world_hit`, or the damage box — the same nodes are visited whether the glyphs came from a font or from the built-in face.

3. **The compositing is the kernel's, and it is one formula**: per pixel, `c = (fg·a + old·(255 − a)) / 255`, integer floor, channel by channel — deterministic bytes everywhere, pinned by hand at a=0 (untouched), 128 (0x336699 over white = 0x98B2CB), and 255 (exactly fg). The engine's ink clips to the node's own scaled rect — text belongs to the box that declares it, the same law glyph_bit obeys — and to the raster and the transient region clip (the region law holds with engines).

4. **The built-in 8x16 face is the fallback, and the fallback is total**: an absent engine, a refusing shape, or a fontless font_for renders the built-in face's pixels — a law pins the refusing engine byte-identical to no engine at 1/1 AND at 3/2 (the fallback keeps its own logical grid at every scale). A detach frees the derived scratch and leaves no residue: the raster renders the built-in face's bytes again, verbatim (the glyph-cache-is-derived-artifact claim, as a law).

5. **The scratch is a derived artifact with a DEFINED initial state.** The glyph array and the a8 buffer are allocated at attach and zeroed — a lying engine's count (the law's engine claims a thousand glyphs and a thousand bytes) reads the kernel's own zeros, not unallocated memory: dead glyphs draw nothing and advance nothing, the clamps keep the walk total. This was a real defect on the way in (HISTORY): the first clamp read uninitialized scratch — nondeterminism the battery caught as a law failure.

6. **The pen is 26.6 and accumulates**: advances carry their fractions across glyphs (three 0.75px advances land at 2, 2, 3 — a truncating pen would drop the fraction twice; the mutant M58 is exactly that). The subpixel phase reaches `rasterize` (FreeType's own discipline). The metrics' line height steps the line (default 16; a 40px metrics puts line 2's ink 40px down, a law pins both arms).

7. **The carry caps are the channel's own refusals**: an ink box past `WORLD_ENGINE_INK_MAX` draws no ink at all (a glyph the channel cannot carry is ink it was not given — the color-parse law's shape); a scale whose 26.6 cell height underflows 1px refuses the attach outright (-1, the query answers NULL).

8. **Twenty-three battery laws** (L5.72–L5.86 as numbered: attach/detach, the refusals at both scales, the ledger, the runs, the pen, the fractional carry, the alpha blend, the clip, the size, the carry cap, the determinism, the region, the metrics, the chunk, the refused attach, the lying engine), six mutants (M55 the coerced alpha, M56 the dropped line split, M57 the detach residue, M58 the truncating pen, M59 the dropped clip, M60 the unscaled size) — **58/58 killed**. One fault scenario ("engine attach", F32a–d: the two scratch allocations under failure are all-or-nothing; a refused attach renders the built-in face byte-identically; an attach that lands inks). The campaign's invariant I16 renders the twins with the same engine (identical bytes), through a refusing engine (the built-in face's pixels), and after detach (no residue). **The census rows move, machine-paired** (check 8): Laws 291 → **315**, Mutants 52 → **58**, invariants 15 → **16**, floors 16 → **18** (raster.c's totality guard registered with its reason), Fault laws 44 → **48**, Fault scenarios 31 → **32**, Public functions 104 → **106**. Version **v0.25.0**.

## Essence Check

### Q1. Which essence axis does this decision affect?

The presentation axis (L5), the glyph half: "one tree, every channel" now includes glyphs that can be whatever a real font says they are, while the tree, the hit, the damage discipline stay the kernel's. The audit axis: the pixel channel's text stops being the survey's "unaware application" of typography — Latin-1-only, one size — without the kernel gaining one external byte.

### Q2. Does it compress or increase human cognitive bandwidth?

Compression for the consumer: one contract (five function pointers, 26.6 device pixels, an a8 alpha box) replaces re-deriving FreeType's rasterization discipline, HarfBuzz's shaping loop, and the placement math — the kernel owns the pen, the clip, the blend, and the line splitting. The consumer's engine answers glyphs; the kernel does everything the glyphs ride on.

### Q3. Is there a gap between the claim and the implementation?

The kernel half is pinned law by law, including against lying engines. The residual is the consumer half (limitations A14, updated): no engine exists — no FreeType/HarfBuzz adapter, no DirectWrite/Core Text bridge — so every render today goes through the built-in face unless a test engine is attached; the contract's own verification is the battery's deterministic fakes (the honest statement, not a euphemism for "done").

### Q4. What is the cost, and who can verify it?

Per attached raster: a 12KB glyph array and a 64KB a8 scratch (zeroed at attach, freed at detach — zero cost without an engine). Per glyph: one contract call, one alpha blend per ink pixel. Anyone verifies with `make test_world` — the engine laws render known ink at known positions with known alphas; the mutation baseline kills the six contract-breaking mutants.

### Q5. What are the counterexamples?

A script needing per-script itemization inside one line (Arabic + Latin mixed) would find `font_for`'s one-font-per-text too coarse — the chunk boundary and the run contract are where that refinement lands (the R-C1 refutation path: direction and script runs as contract parameters). A font whose glyphs need color subpixel rendering (ClearType RGB) would find a8 monochrome the wrong surface — the a8 is v1's honest channel; RGB stripes are a contract extension, registered as the adapter half's concern.

The figurehead: David Turner (FreeType's author — the rasterization discipline this contract borrows: subpixel phases, alpha coverage, caller-owned buffers) and Behdad Esfahbod (HarfBuzz's maintainer — the scope statement this leg's split quotes). Knuth rides from ADR-0111/0126 by the same right: the box-and-glue model this contract's advances and offsets restate.

## Verification

- `make test_world` — **315/315 laws** (twenty-four new: L5.72–L5.86 as numbered, the b/c/d arms included).
- `make fault_world` — **810/810 law evaluations over 594 runs**, both modes; the "engine attach" scenario held (all-or-nothing through both scratch allocations).
- `scripts/mutation_baseline.sh` — **58/58 killed** (M55–M60 new).
- `make fuzz_world` — 20,000 iterations, all sixteen invariants held (I16 new).
- `make check-coverage` — PASS; ten kernel sources; raster.c's floor 2 → 4 with the totality guard's reason registered.
- `make check-examples` — all four stdout tours PASS byte-identically (the built-in fallback did not move; the engine path rides the same walk).
- ASan+UBSan: battery, fault battery, campaign — clean.
- All gates green (build-sync at ten sources, docs incl. the census's moved rows, essence — the Turner/Esfahbod lineage admitted with its precedent, deprecation, compression, links, sections, lifecycle, adoption, freshness — the API reference names both new declarations and the contract types).

## Consequences

### Positive

- The four-leg instrument redesign lands WHOLE: a11y (ADR-0123), IME composition (ADR-0124), density (ADR-0125), positions (ADR-0126), and now glyphs — every kernel half built and pinned; every consumer half carved off and registered.
- The pixel channel's text can become whatever a real font says, without the kernel linking one byte of one library.
- The fallback discipline is total and byte-pinned — no consumer can end up with worse text than today by attaching a broken engine.

### Negative

- Two more public declarations to keep paired (106, machine-checked) and five contract fields to document precisely (the 26.6/a8/phase conventions are now API surface).
- A lying engine is inside the kernel's trust boundary by contract (it writes into the kernel's scratch); the kernel defends the totals but not the bytes — stated, not hidden.

### Neutral but real

- The 26.6 pen and the a8 blend are the contract's exact conventions — changing either moves every engine consumer; the Regression Clause lists them as survivors.
- The REDUCED rung's placeholder bars keep the built-in grid while an engine is attached (the placeholder cannot know the engine's extents without paying the shaping it exists to avoid — the wireframe is the fallback's, stated in CAVEATS).

## Known issues

- **Issue**: no engine exists; every render runs the built-in face. **Why accepted**: A14 registers the adapter half (FreeType/HarbBuzz, DirectWrite, Core Text); the contract's own verification is the deterministic fakes, which cover every arm the real engines will drive.
- **Issue**: `font_for` chooses one font for a whole node's text; mixed-script lines itemize poorly. **Why accepted**: the run/chunk boundary is the refinement point; the R-C1 path names it. No real consumer exists yet to price it.
- **Issue**: the REDUCED rung's bars approximate under an engine. **Why accepted**: the placeholder's job is cheaper-than-glyphs; measuring the engine's extent costs the shaping itself. CAVEAT states it.
- **Issue**: a8 is monochrome. **Why accepted**: subpixel color stripes (ClearType) are a rendering strategy the consumer half owns; the a8 is v1's honest surface and the blend law's subject.

## Alternatives Considered

### Embed stb_truetype in the kernel
What: single-file rasterization, no shaping. Why rejected: no shaping (CJK, Arabic, conjuncts stay broken), no hinting, self-declared "NO SECURITY GUARANTEE" — the font-parsing attack surface moves INTO the kernel; the zero-dependency charter buys nothing.

### Embed FreeType + HarfBuzz
What: the real thing, linked in. Why rejected: the kernel links tens of thousands of lines; the charter ends; the audit axis loses "zero external dependencies" as a measurable claim. The contract gets the same glyphs through one seam.

### Consumers draw their own text
What: the pixel channel stops drawing text; apps render it. Why rejected: the channel stops agreeing with `world_hit` and the damage box — exactly the consistency the kernel exists to own (the design's refusal (3)).

### The kernel implements USE (universal shaping engine)
What: data-driven shaping from the font tables. Why rejected: USE is a GSUB/GPOS table interpreter — implementing it IS embedding a shaping engine; the contract is the smaller honest half.

## Refutation Criteria

This decision is wrong if: (a) a real engine through this contract renders visibly wrong text that the contract cannot express (missing glyph fields, no direction, no cluster mapping — R-C1: the position model or the contract is too small, and the fix is contract parameters, not kernel shaping); (b) the fallback stops being byte-identical after a detach (the residue law fails — the derived-artifact claim is false); (c) two identical scripts with the same engine ever diverge by a pixel (the blend or the scratch is nondeterministic); (d) a consumer proves the a8 surface cannot carry a real font's quality at all (the contract is the wrong surface, and a richer rasterize parameter lands).

## Regression Clause

If a successor reopens this decision, the invariants that survive: the engine never enters the ledger; the built-in face is the total fallback, byte-identical at detach and at refusal; the scratch is derived, zeroed, disposable; the pen is 26.6 and accumulates; the blend is the one integer formula; the ink clips to the node. What may be reopened: the contract's parameters (script runs, direction, color subpixel — the R-C1/D paths), the caps' sizes, and the adapter half itself.

## Paradigm Check

### P1. What problem does the system solve?
The ledger that shows itself — now in whatever glyphs a real font has, through a seam the kernel owns and nothing it links.

### P2. What are the system's boundaries?
The kernel stops at the contract: the fonts, the shapers, the hinting are the consumer's, called through five pointers.

### P3. What are the system's primary abstractions?
Unchanged: the ledger, the fold, the frame, the raster. The engine is the raster's transient guest — the world never sees it.

### P4. What is persistent, what is transient?
The pixels and the ledger persist; the engine, its scratch, and every glyph answer are transient — detach leaves no residue, by law.

### P5. Who may change what?
The consumer owns the engine and the fonts; the kernel owns the pen, the clip, the blend, the lines, the fallback. Neither crosses.

### P6. How does the system perceive itself?
The battery's deterministic engines are the kernel's self-knowledge: every contract arm has a law, including the lying one.

### P7. Through what channel does a human perceive change?
The text on the screen — able to become real typefaces the day a consumer attaches a real engine, without the kernel changing one line.

## CAVEATS

- The 26.6/a8/phase conventions ARE the contract: an engine assuming logical pixels or 1-bit alpha renders wrong by its own error, visibly.
- The a8 blend is integer floor — a perceptual midpoint (0x80 alpha over white is not exactly 0x80) is not this channel's promise; determinism is.
- The REDUCED rung's placeholder bars keep the built-in grid under an engine (the wireframe is the fallback's, not the engine's — measuring the engine's extent costs the shaping).
- A run past the glyph cap (512) shapes in chunks at the consumed boundary — the shaping-context break is the contract's stated approximation; real engines shape most scripts in small windows, but a pathological run loses cross-boundary context.
- A lying engine is trusted with the scratch it writes into (the contract's honesty); the kernel clamps the totals it can — count, bytes — and reads only zeros past what was written.
- What a real font actually renders is unverified until the adapter half lands; the fakes pin the kernel's half, not FreeType's.

## HISTORY

- 2026-12-31: Proposed and landed in one batch (the text engine contract; v0.25.0). The instrument's scars, four: (1) the first blend mutant (M55) SURVIVED — it skipped alphas 1..127, and no law probed that range; the mutant now coerces alpha to 255, which the a=0 arm of the blend law kills (the lesson: mutants must attack what the laws actually pin); (2) M56's sed pattern carried `[len]` unescaped — a BRE character class, not the literal text; the baseline SKIPped it and said so, twice, until the brackets were escaped (the baseline's own honesty doing its job); (3) the metrics law first ran on a 20px node and expected ink 42px down — the node's own rect clipped it (the clip law enforcing itself against its author); (4) the real one: the lying-engine clamp first read UNINITIALIZED scratch — the count clamp bounded the read but not its contents, so two rasters with two mallocs could disagree (nondeterminism); the fix is the zeroed scratch, a derived artifact with a DEFINED initial state, and the lying-engine law pins it. One more small scar: the fault scenario's first law asserted the refusal contract on the arms where the RASTER itself refused — a NULL raster carries no engine question; the law now says exactly that (F32d).

## References

- Code: [src/world/raster.c](../../../src/world/raster.c) (`world_raster_set_engine`, the 26.6 pen `w26_px`/`w26_phase`, `a8_blend_set`, `ink_box`, `draw_run_engine`/`draw_text_engine`, the zeroed scratch); [include/planex/world.h](../../../include/planex/world.h) (the contract, the caps, the two declarations); [tests/test_world.c](../../../tests/test_world.c) (the five fake engines, L5.72–L5.86); [tests/fault_world.c](../../../tests/fault_world.c) (the "engine attach" scenario); [tests/fuzz_world.c](../../../tests/fuzz_world.c) (I16, the campaign engines).
- The redesign: the 2026-12-31 from-zero instrument survey (HarfBuzz's scope statement; FreeType's rasterization and subpixel-positioning docs; Core Text and DirectWrite as platform libraries; stb_truetype's own README caveats — every quote grepped from a saved primary in the workspace's instrument research).
- The tradition: D. Turner et al., The FreeType Documentation (rasterization into caller-owned buffers, subpixel phases); B. Esfahbod et al., the HarfBuzz manual (the scope statement the split quotes); D. E. Knuth, The TeXbook, 1984 (boxes, advances, glues — the pen's own ancestors).
