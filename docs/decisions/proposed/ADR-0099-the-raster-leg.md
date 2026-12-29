<!--
freshness: { owner: "oldaying", reviewed: "2026-12-28" }
-->

# ADR-0099: The raster leg — the pixel channel returns to main

## Status

Proposed (2026-12-28)

## Context

ADR-0098 removed the legacy line and registered the cost honestly: "until the backend leg lands, this repository cannot open a window, shape text, or drive a screen reader." The kernel's only output channel was stdout — the canonical serialization and the dump. The registered legs were "the window-backend leg (Acta presentations on the existing plane-3 backends)" and, implicit in its Known Issues, the recognition that a UI kernel whose human-facing channel list is one line long is a ledger with a print function, not a UI.

This ADR takes the first leg of that path: **pixels on main, now, without a window system**. The archived tree's headless backend (`src/present/headless.c` at tag `legacy-band-kernel-2026-12-28`) proves the shape the repo already believes in: a software raster, no platform dependency, byte-deterministic output files, CI-verifiable on every platform the battery runs on. What that backend lacked — what made it a legacy file rather than a law — is that its render path was its own truth: it walked the Relation/Estimate graph the legacy face owned, a second walk beside the legacy serializer's. Porting that shape into Acta without porting that defect is the whole design problem of this ADR.

The Acta kernel already has the harder half of the no-drift law in place: `acta_serialize` renders the committed frame's tree once, to canonical bytes, and every byte-channel drains it (ADR-0097, L5). The question this ADR answers: **what is the pixel-channel form of the same law?** The answer follows from L5's own text — "every channel (display, a11y, test snapshot) serializes the SAME canonical bytes — no drift by construction." Pixels are not bytes; a pixel channel cannot serialize the canonical bytes. It can do the structural equivalent: walk the SAME committed frame's node array, in the same preorder the serializer and the hit-tester use, so there is no second tree, no second walk order, no second truth — only a second projection of the one tree the ledger already attests.

The lineage this answer belongs to is old and specific: Sutherland's Sketchpad (AFIPS Spring Joint Computer Conference, 1963) already drew the display as a projection of a declared structure — the picture was the object graph's view, never a second copy of it; and Conal Elliott & Hudak's functional reactive animation ("Functional Reactive Animation", ICFP 1997) made the rendering step a pure function of the behavior's current value — the display is derived, never consulted, never mutated back. This ADR is the same discipline one level down: the raster is a pure function of the committed frame, and the frame is already attested history.

## Decision

1. **The pixel channel is a law-5 channel, not a backend.** `acta_raster_render(a, r)` projects the last committed frame into a caller-owned software raster (`src/acta/raster.c`, public face in [acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h)). It reads the frame's flat node array — the same array `acta_serialize` and `acta_hit` answer to — and writes nothing back. There is no window, no event loop, no platform face: the channel is a pure function of (committed frame, raster extent).
2. **The declared-visuals law: the channel invents nothing.** A node paints a box iff it declared a rect; the box's fill is the node's `bg` flag (default white `#FFFFFF`). A node paints ink iff it declared BOTH a rect and text; the ink color is the `fg` flag (default black `#000000`), the face is the 8x16 bitmap font. The canvas clears to the root's `bg` flag. Colors parse as `#RRGGBB`; an unparseable color counts as absent (defaults apply) — the channel never guesses. No role palette, no theme engine, no inferred colors: every visible choice is a declared flag, serialized in the frame entry's payload, replayable from the ledger.
3. **Containment and paint order reuse the kernel's existing rules, verbatim.** A rect covers the integer pixels whose top-left corner lies inside `[rx, rx+rw) × [ry, ry+rh)` — the same containment `acta_hit` uses, so **what you can hit is what you can see** (a battery law, not a slogan). Tree order is paint order: later nodes paint over earlier ones — the same preorder the hit tie-break encodes. Text clips to its node's own rect and to the raster.
4. **The BMP writer is byte-deterministic by shape.** `acta_raster_write_bmp` writes a 24-bit BITMAPINFOHEADER BMP (bottom-up rows, 4-byte padding, no timestamps, no color tables): the 54 header bytes are a pure function of the pixel array. The same raster always writes the same bytes — pinned by writing twice and byte-comparing (battery law L5.18), the same determinism discipline the master law applies to dumps.
5. **The font is a port, not an inheritance.** The 95-glyph 8x16 table is byte-identical to the archived `font.c` table (public domain, adapted from classic console fonts) at tag `legacy-band-kernel-2026-12-28` — ADR-0098's sanctioned resurrection path, used for data, not code structure. The drawing law (anchor, clip, advance) is Acta's own and lives in this ADR.
6. **The node layout moves to `acta_internal.h`.** The channel reads node fields (rect, text, flags) rather than calling setters; the internal header now carries the layout, `present.c` remains the only file that mutates nodes, and the public face stays opaque. This is the kernel-internal form of the one-tree law: the reader and the writer share one layout, checked by one compiler.
7. **Version v0.12.0** (architecture line: still v9 — a channel joined the existing law-5 face; no law changed). The battery grows from 53 to **64 laws** (L2.12 + L5.9–L5.18: extent, canvas, fill+unparseable-default, glyph, clip, paint order, hit/see, render determinism, rebuild determinism, BMP determinism — plus L2.12, the redo-at-head boundary law that kills the M2 mutation-baseline survivor ADR-0098's "5/5" verification claim missed; the baseline is 5/5 again, and this time machine-witnessed). A second tour joins the corpus: `examples/acta_pixels.c` + its committed golden (the tours are now two).

## Essence Check

### Q1. Which essence axis does this decision affect?

The physical axis — the one axis ADR-0097 explicitly left untouched ("Acta v1 is stdout/headless only"). The channel changes nothing about state (L2), time (L1), or the act path (L6): it is a read-only projection of an already-committed frame.

### Q2. Does it compress or increase human cognitive bandwidth?

**Compressions:** "the kernel cannot draw" is retired; the mental model stays one-channel-simple — every visible choice is a flag the serializer already carries, so reading a frame's JSON is reading its pixels' recipe; hit and sight share one containment rule and one order rule.

**Increases:** one more API group to learn (~8 functions); the flags vocabulary gains visual semantics (`bg`/`fg`); apps that want pixels must declare rects and colors explicitly — there is no default styling to hide behind.

**Net assessment:** compresses — the channel's whole law is five sentences, and it reuses two rules the kernel already had.

### Q3. Is there a gap between the claim and the implementation?

Claim: the pixel channel renders the committed frame's declared visuals, deterministically, sharing one tree with every other channel. Implementation: `src/acta/raster.c` (one walk over `a->frame_nodes`, the array `acta_frame_end` builds and `acta_serialize`/`acta_hit` answer to); ten battery laws (L5.9–L5.18) pin extent, canvas, fill, defaults, glyph, clipping, paint order, hit/see consistency, double-render determinism, rebuild determinism, and BMP byte-determinism; `examples/acta_pixels.c` + golden pin the tour. Residual: the face is one 8x16 bitmap font, ASCII 32–126 — no shaping, no IME, no window, no a11y bridge; those remain the registered backend legs against the archive tag.

### Q4. What is the cost, and who can verify it?

- **Cost:** ~330 lines of new kernel code (half of it the ported font table); the node layout is now shared through the internal header (a coupling, made explicit and documented rather than avoided); the battery grew by ten laws.
- **Who can verify:** anyone running `make test_acta` (64/64), `make check-examples` (both goldens), or `./build/acta_pixels out.bmp` and opening the file. The determinism claim needs no trust: two runs, `cmp`.

### Q5. What are the counterexamples?

- Rich typography (shaping, fallback fonts, CJK): the bitmap face cannot express it; the archived shaping stack is the future leg's material. Counterexample stands, registered.
- Animation at frame rate on real hardware: the raster is software, per-pixel, and re-renders the full frame; the LOD ladder (L8) exists for exactly this and is not yet wired to the channel. Registered as the channel's known issue.
- A windowed app still needs the window leg: this ADR's pixels are an in-memory surface plus a file format, not a platform surface.

**Scope statement:** this decision covers the pixel channel's law and its first implementation. It does not cover window-system integration, text shaping, IME, accessibility bridges, or incremental rendering — each remains a registered leg under the same L5 contract.

## Verification

- [x] `make test_acta` → 64/64, ALL LAWS VERIFIED (L2.12 + L5.9–L5.18 are this ADR's eleven).
- [x] `make check-examples` → acta_counter PASS, acta_pixels PASS (goldens pinned; the pixel tour's golden includes the pixel-array FNV-1a and the BMP byte count).
- [x] `make check-build-sync` → 2 examples, 5 src files, both build systems, all run-* targets resolve.
- [x] The BMP layout verified externally (Python/PIL on the written file): canvas, title fill+ink, two button fills, status bar, and the between-buttons gap all sample at their declared colors.
- [x] The ported font table is byte-identical to the archive tag's (`git show legacy-band-kernel-2026-12-28:src/present/font.c` vs `src/acta/raster.c` — the 95×16 table diffed empty).

## Consequences

### Positive

Main can draw again: a UI kernel whose ledger attests every visible choice in flags now has a channel that renders exactly those choices; the "cannot render" asterisk on ADR-0098's honest ledger closes its first half; CI gains a pixel-determinism gate for free (the battery and the golden both run on every platform the manifest runs on, Windows included).

### Negative

The flags vocabulary is now load-bearing for visuals (`bg`/`fg` are reserved keys in practice, not just convention); the shared node layout in the internal header is a real coupling between present.c and raster.c that the compiler checks but reviewers must know about.

### Neutral but real

The battery count is a snapshot again (64 today; the count is not the claim — the coverage is); the pixel tour's golden pins an FNV over the pixel array, which detects any drift in the channel, the font, or the drawing law with equal blindness — a drift there owes a golden regeneration and a reason in the commit.

## Known issues

- **Issue**: one 8x16 bitmap face, ASCII 32–126; bytes outside that range advance the cursor and draw nothing. **Why accepted**: the face is ported, public-domain, and pinned; typography is the shaping leg's question, not the channel's. **Tracking**: the backend legs. **Mitigation**: apps format their own strings (`snprintf` into `acta_node_text`), which is the Acta way — declared text, not formatted value.
- **Issue**: full re-render per `acta_raster_render` call; no incremental repair, no LOD wiring. **Why accepted**: L4's readout already measures the repair pipeline; wiring `acta_budget_decide` to channel effort is a law-8 leg, designed against measured cost. **Tracking**: the L8 integration leg. **Mitigation**: the repair readout tells the app what changed; the app decides when to re-render.
- **Issue**: `value` fields do not render — only `text` does. **Why accepted**: pixels render what the app declared for humans (text); the typed `value` rides the canonical bytes for channels that want typed data (a11y, snapshots). Two renderings of one number would be a drift risk. **Mitigation**: none needed; the example formats `count = %d` into text.

## Alternatives Considered

### Port the archived headless backend whole (windows, stdin event scripts, BMP-per-frame)

What: resurrect `headless.c` and `fb.c` from the tag, adapt them to Acta. Why rejected: the headless backend owns a window abstraction, an event-pump contract, and its own render walk — porting it imports the second-walk defect this ADR exists to avoid, and its event loop answers a question (drive a window from stdin) the Acta kernel answers differently (commands are typed acts, L6). The channel is ported; the backend is not.

### Parse the canonical serialization into the raster (render the JSON)

What: the raster parses `acta_serialize`'s bytes and draws what it parses — the literal "same bytes" reading of L5. Why rejected: the kernel's own design bar is "no payload parsing anywhere" (ADR-0097, the entry struct's comment); a parser is a second tree with a bug surface, and bytes→tree→pixels is strictly more drift-prone than tree→pixels. The structural one-walk form keeps the law's intent (one truth) without the parser.

### Defer pixels until the full window/backend leg (one big leg)

What: keep main stdout-only until X11/Win32/Cocoa integration is designed, land everything at once. Why rejected: the registered cost in ADR-0098 ("cannot open a window, shape text, or drive a screen reader") is paid per day, and the window leg's platform matrix (three window systems, CI gating per platform) is weeks of surface; the raster leg's surface is one file and every platform the battery already runs on. Sequencing the deterministic core of the pixel path first also forces the no-drift law to be answered before any platform noise can blur it.

### A role-based default palette (buttons are gray, labels are white, …)

What: default fills per `role` string, so undeclared apps still "look right." Why rejected: every default color is a color the channel invented — an undeclared visual the serializer cannot attest and the ledger cannot replay. The declared-visuals law (default white canvas, default black ink, everything else a flag) costs apps five extra lines and buys the property that **the frame entry's payload is the complete recipe for the pixels**.

## Refutation Criteria

This decision is wrong if: (a) a second render walk appears beside the raster's (evidence: any code path that draws from something other than the committed frame's node array — then the one-tree law was decorative and the channel must be rebuilt around the serialization or vice versa); (b) the hit/see identity breaks in practice (evidence: a point whose `acta_hit` node and covering pixel disagree — the containment or order rules have diverged); or (c) the golden's FNV drifts across platforms for an identical frame (evidence: the channel smuggled platform state — endianness, uninitialized padding, locale — and the determinism claim is false outside the dev box).

## Regression Clause

If a successor reopens this decision, the declared-visuals law and the one-walk law survive for every pixel channel they still govern: a successor may add channels, faces, and formats, but may not add an invention (a pixel whose color derives from anything but the committed frame's declared fields) or a second walk (a render path that reads anything but the committed frame's node array) without naming the measured cost and citing the failed law.

## Paradigm Check

### P1. What problem does the system solve?

Coupling a slow intentional system to a fast computational system through a shared, attested record of acts. This ADR widens the coupling's human-facing end: the record now reaches pixels, not just bytes.

### P2. What are the system's boundaries?

The channel ends at the pixel array and the BMP file. Window systems, displays, and input devices remain outside — the ledger's boundary (state ≡ fold) is unchanged.

### P3. What are the system's primary abstractions?

The eight laws, unchanged. The raster is a projection of L5's tree, not a ninth abstraction — that is the whole point of the one-walk law.

### P4. What is persistent, what is transient?

The ledger persists; the frame tree is transient per frame; the raster is transient per render (a projection of a projection — it owns no state the ledger does not attest).

### P5. Who may change what? (the permission model)

Unchanged: everything mutates through `acta_commit`. The channel writes only its own pixel buffer; `acta_raster_render` takes a `const acta *` — the channel cannot mutate the kernel, structurally.

### P6. How does the system perceive itself?

By folding its ledger, unchanged. The channel adds no introspection; it consumes the frame the kernel already built.

### P7. Through what channel does a human perceive change?

One typed presentation tree — serialized to canonical bytes for machines, projected to declared pixels for eyes, same walk, same order, same tree.

## CAVEATS

- "The pixel channel is back" is a claim about a software raster and a file format. A window, a font stack, and a screen-reader bridge are still future legs; any doc or talk claiming main "has a GUI" overreads this ADR.
- The `bg`/`fg` flag keys are conventions with law status inside the channel but no registry yet; a future ADR that adds more visual flags (border, image, z-hints) owes the flags a spec page and the glossary a refresh.
- The FNV in the pixel tour's golden is a checksum, not a certificate: it proves "different from before," and its regeneration is a review event, not a routine.

## HISTORY

- 2026-12-28: Proposed and landed in one batch (the first pixel path on main since ADR-0098; the battery at 64 laws, the tours at two, the version at v0.12.0; the M2 mutation-survivor gap found and closed in the same batch — the baseline back to 5/5, machine-witnessed).

## References

- Code: [src/acta/raster.c](https://github.com/oldaying/Planex/blob/76db42f/src/acta/raster.c); [include/planex/acta.h](https://github.com/oldaying/Planex/blob/76db42f/include/planex/acta.h) (the pixel-channel section); [examples/acta_pixels.c](https://github.com/oldaying/Planex/blob/76db42f/examples/acta_pixels.c) + [examples/acta_pixels.expected](https://github.com/oldaying/Planex/blob/76db42f/examples/acta_pixels.expected); [tests/test_acta.c](https://github.com/oldaying/Planex/blob/76db42f/tests/test_acta.c) (L5.9–L5.18)
- The ported material: tag `legacy-band-kernel-2026-12-28`, `src/present/font.c` (the 8x16 table, public domain) and `src/present/fb.c` (the fill/glyph idioms the channel's drawing law rewrites)
- The law this channel serves: ADR-0097 (L5, the no-drift law); the removal that registered the gap: ADR-0098 (its Known Issues and Consequences)
- The channel determinism's siblings: the master law (M.1) and the canonical tour's golden — same discipline, different surface
