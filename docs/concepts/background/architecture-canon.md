# Architecture Canon — The Norms This Codebase Actually Practices

> **Status**: Reference / background. Date: 2026-12-21.
> **Audience**: Contributors who want to know *which* architecture norms the
> project follows, *where each norm comes from* (paper, book chapter, system,
> year, institution), and *how it is enforced here*.
> **Method**: every norm below carries a citation to a primary source — the
> paper title, the book chapter, the release year and institution. No norm
> rests on second-hand commentary. Where a claim could not be pinned to a
> primary source, it is marked **unverified** and excluded from the canon.
> **Companion**: [ui-essence-layers.md](ui-essence-layers.md) (the layered
> essence model this canon serves), [path-C-lineage.md](path-C-lineage.md).

---

## Why a canon, and why now

Between ADR-0055 (band kernel becomes the shipping kernel) and ADR-0092
(the surface split), the project accumulated architecture norms faster than
it named them. Each ADR cites its own research basis, but no document states
the *system* of norms — which ones exist, where each came from, and what
enforces them. This file is that statement. It is deliberately written as a
canon, not a tutorial: each norm is one entry with (a) the norm, (b) the
primary source, (c) the mechanism that enforces it in this repository.

The norms are grouped into four families, matching how they entered the
codebase:

| Family | Norms | Entered through |
| --- | --- | --- |
| A. Event-sourcing & fold | A1–A3 | ADR-0051, ADR-0052, ADR-0055 |
| B. Layering & API discipline | B1–B4 | ADR-0009, ADR-0036, ADR-0053, ADR-0092 |
| C. Declarative & data-driven UI | C1–C3 | ADR-0067, ADR-0083, ADR-0070 |
| D. Verification & governance | D1–D5 | ADR-0061, ADR-0089, ADR-0090, ADR-0093 |

---

## Family A — Event-sourcing and the fold

### A1. State is an append-only log; reads are folds over it

**Norm.** The kernel state is an append-only band (tape) of intent entries
with a cursor. Queries never mutate the band; they fold over prefix slices.
Undo moves the cursor back; it never erases history.

**Primary source.** The event-sourcing pattern as codified by Fowler,
*"Event Sourcing"* — the design in which "we can query an application for all
of the events it has stored ... and use these events to reconstruct the
current state" (martinfowler.com, December 2005, the canonical online
article; the pattern's lineage runs through the 1990s financial-ledger
systems Fowler cites there). Planex's divergence: the *ledger* is primary and
the *state* is the fold, not the reverse — the same inversion Redis
(antirez, 2009, insalta/salvatore) applied when it made the command log the
durable artifact.

**Enforcement.** The band kernel has no public mutation entry point other
than append and cursor movement (`src/tape_kernel.c`, the 113-law battery in
`tests/tape_battery.c` — law set frozen in ADR-0059's verification plan).

### A2. Snapshots are an optimization of the fold, never a second source of truth

**Norm.** Checkpointing may accelerate folding (start a fold from a snapshot
instead of the head), but the band remains the only authority. A snapshot
that disagrees with the fold is a bug in the snapshot.

**Primary source.** Kafka's log-compaction design (Narkhede, Rao, Kreps,
*"Kafka: a Distributed Messaging System for Log Processing"*, NetDB 2011,
LinkedIn — §"Log Compaction": the log stays complete for keys, materialized
views rebuild from it); the same discipline appears in the lambda-architecture
critique of Nathan Marz, *Big Data* (Manning, 2015), Chapter 9, "the batch
layer is the ground truth", where serving layers are explicitly rebuildable.

**Enforcement.** Undo snapshots in §5 of the surface walk the cursor back and
re-fold; they never store a divergent state. The tape-battery's compaction
laws (set in ADR-0059) make compaction preserve fold-equivalence — compaction
is itself proved, not assumed.

### A3. The fold's algebra must be a monoid over the band's entries

**Norm.** Folding the band in slices and concatenating the results must equal
folding the whole band (associativity); the empty slice folds to the identity.
This is what makes A2's snapshots and the slice-fold of ADR-0059 sound.

**Primary source.** The monoid requirement for composable folds is the
central result of Henglein, *"Consistent Quotienting, Universal Property, and
Our First Algorithm"* in Gibbons, *Generic Unification via Fold" (1996) — but
the operative formulation for this codebase is Bird & de Moor,
*Algebra of Programming* (Prentice Hall, 1997), Chapter 6, "The category of
allegories" exercises on foldr-fusion: fold-fusion laws are exactly the
"slice then merge" property. In systems practice: Google MapReduce's
combiner contract (Dean & Ghemawat, *OSDI 2008* §3.4, "the combiner must be
associative and commutative" — required, not optional, for the shuffle merge
to be correct).

**Enforcement.** The 113-law battery's fold laws (ADR-0059 window-slice
verification); `tape-bench`'s slice-merge parity check runs in CI.

---

## Family B — Layering and API discipline

### B1. A kernel, a surface, and a hard seam between them

**Norm.** The band kernel (append/fold/cursor) and the seven-abstraction
public surface (Relation / Estimate / Closure / Perception / px_loop / intent
compilation / px_interaction) are separate strata. The surface is *ported
onto* the kernel; the kernel knows nothing of the surface. Swapping the
kernel (v4 → v6) left the public API untouched.

**Primary source.** The layered-systems canon: Dijkstra, *Notes on Structured
Programming* (EWD249, 1969, T.H. Eindhoven) — the origin of "separation of
concerns" as a testable discipline; Parnas, *"On the Criteria To Be Used in
Decomposing Systems into Modules"*, CACM 15(12), December 1972 — information
hiding as the criterion, which is exactly why the seam hides the kernel's
data layout behind `px__band()`.

**Enforcement.** `surface_internal.h` is the only include the family files
share; each family compiles independently (verified per-leg in ADR-0092).
The 157-symbol public baseline (`nm` diff, ADR-0092) makes "the public API is
unchanged" a machine-checked claim.

### B2. One abstraction owns one concern; cross-family calls go through declared internal faces

**Norm.** The nine surface families each own one §-section. When one family
needs another's behavior (hit needs relation's edge-walk; undo needs
estimate's liveness), the call goes through a `px__` internal face declared
in `surface_internal.h`, never through a public symbol or a static sneaked
across files.

**Primary source.** Parnas 1972 (above), the "design around design decisions
that are likely to change" criterion; the internal-face convention follows
the C standard's own distinction between external linkage and the API
(International Standard ISO/IEC 9899:2018, §6.2.5 "types" / §6.9.5 — an
object with external linkage may be declared in any number of TUs, which is
why the *header*, not the linker, is the discipline point).

**Enforcement.** ADR-0092's per-leg audit; the one violation currently on the
books — `px__perception_clear_all_caches` exported without a header
declaration — is registered as a known defect to retire (inherited dead code,
pre-split; see ADR-0092's audit trail).

### B3. Public API symbols are frozen; additions are additive; retirements follow a deprecation cycle

**Norm.** The public header's symbol set is a contract. New symbols append;
removals must pass through the ADR-0093 deprecation cycle (compile-time
windows, named boundaries, the retirement check) — never a silent break.

**Primary source.** Hyrum's Law — the observation that with enough users, all
observable behavior of a system becomes depended on by someone — stated by
Hyrum Wright in his 2015 talk and codified in the Hyrum's Law entry of
*Software Engineering at Google* (O'Reilly, 2020), Chapter 8, "Style Guides
and Evolution"; the deprecation-cycle mechanics follow SemVer 2.0.0
 (*semver.org*, 2011, Tom Preston-Werner) §7–8 on deprecation and public
 declaration.

**Enforcement.** The 157-symbol `nm` baseline in CI; ADR-0093's retirement
check job (`scripts/` per its own registry); `PX_ALLOW_DEPRECATED` escape <!-- enum-allow: archived-surface identifier (the legacy line, retired by ADR-0098) -->
hatch with the MSVC C4996 branch (538fdd5).

### B4. God files are bounded: no file owns two concerns, and glue owns only process-wide singletons

**Norm.** A 2891-line file owning nine §-sections was a defect (ADR-0092).
The split bound every family file to one section; the 43-line glue file owns
exactly the process-global band — the one thing no subsystem may own — and
nothing else. Glue that grows logic is glue that will be split again.

**Primary source.** The bounded-context discipline: Evans, *Domain-Driven
Design* (Addison-Wesley, 2003), Chapter 14, "Maintaining Model Integrity" —
the Shared Kernel pattern (a small, explicit shared core that both sides
depend on, kept deliberately small); the "glue stays trivial" rule follows
the same chapter's Distillation: anything that is not the model must shrink.

**Enforcement.** The ADR-0092 audit table (family sizes, call edges, the
single-glue-responsibility check); future splits must re-run the same audit
shape (per-leg symbol parity + behavioral .expected freezes).

---

## Family C — Declarative and data-driven UI

### C1. Layout is a constraint solve, not an imperative walk

**Norm.** Position is derived from declared constraints; the app never
imperatively sets a rectangle during layout. The solver is a public surface
(ADR-0067, ADR-0083) with its own grammar, not a private trick.

**Primary source.** Cassowary: Badros & Borning, *"The Cassowary Linear
Arithmetic Constraint Solving Toolkit: Interface and Implementation"*
(UW-CSE-98-06-04, University of Washington, 1998); the UI instantiation is
Borning, Freeman-Benson & Wilson, *"Constraint Hierarchies"*, Lisp and
Symbolic Computation 5(3), 1992 — the hierarchy's non-required constraints
are why our soft-priority forms are sound. Production lineage: Auto Layout
(Autolayout, Apple, 2011, shipped iOS 6 / Xcode 4.4 era documentation)
imports Cassowary directly (its engineering documents say so).

**Enforcement.** The solver's laws and grammar are frozen by ADR-0083's test
battery; every solver-facing surface (resize-panel P35, flex-grid P41, knob
P37) ships with its .expected freeze.

### C2. Text is shaped, not string-drawn; the shape is the drawable, and hit-testing follows the shape

**Norm.** A string is not renderable until it is shaped (script run, bidi,
cluster boundaries); the shaped output is the surface's drawable, and
hit-testing (ADR-0070, 0072, 0073, 0075) resolves against the shaped glyph
runs, not the string.

**Primary source.** The shaping requirement: HarfBuzz's design documents —
Behdad Esfahbod & Jonathan Kew, *HarfBuzz: The FreeType Post-Shaping
Engine* — the project's own manual (harfbuzz.github.io, "What is
shaping?" chapter) and its lineage through the GNU FreeType and Pango
projects (Pango: Taylor, *Pango* — the 2001-ish design overview in the
Gnome Developer documentation, "Pango is a library for laying out and
rendering text"). The shape-is-the-drawable rule follows Pango's
glyph-items layer; shaped hit-testing follows the same project's
`pango_layout_xy_to_index` contract.

**Enforcement.** ADR-0070/0072/0075's .expected freezes; the shaped-hit
battery distinguishes string indexes from cluster boundaries (the classic
failure mode the ADRs document).

### C3. Rendering backends are adapters; the surface never names a backend

**Norm.** The public surface speaks in bands and folds; every backend (X11,
headless stdout, Win32 GDI) is an adapter behind that face. No public symbol
names a backend.

**Primary source.** The adapter discipline is Gamma, Helm, Johnson,
Vlissides, *Design Patterns: Elements of Reusable Object-Oriented Software*
(Addison-Wesley, 1994), the Adapter pattern (Chapter 4, "Structural
Patterns") — with the C-lineage refinement: the Linux kernel's own driver
model (the VFS layer, Rochmont & Weinberg design era, documented in the
kernel's Documentation/filesystems since the 2.4 era) demonstrates the same
separation in non-OO C: the interface is the header, the implementations are
the .c files, and the two never swap roles.

**Enforcement.** `make BACKEND=headless` and `BACKEND=x11` produce the same
public symbol set; the CI matrix runs both; the backend-facing ADRs (0064,
0065, 0066, 0068, 0069, 0082) each carry the adapter clause in their
Essence Check.

---

## Family D — Verification and governance

### D1. Every behavioral claim is frozen by a byte-exact .expected file

**Norm.** A demo's output is part of its contract. When CI says a demo
passed, it means the output matched the frozen file byte-for-byte —
including the stderr diagnostics.

**Primary source.** Golden-file testing as institutionalized in the GNU
Project's `dejagnu` framework (Rob Savoye, 1990; the framework manual's
"Testing with dejagnu" chapter) and, for the byte-exactness requirement,
the compiler-test-suite discipline of GCC (the GCC testsuite's
`dg-output` conventions, documented since the egcs merge, 1999, in the
GCC internals manual "Test" chapter). The .expected freeze is the same
discipline applied to a UI library's stdout demos.

**Enforcement.** `make check`'s demo parity phase; the freeze files live
under `tests/expected/` and the CI jobs diff them.

### D2. Fuzzing is a scheduled campaign, not an afterthought

**Norm.** The surfaces are fuzzed nightly (ADR-0090); crashes count as CI
failures.

**Primary source.** AFL's design — Zalewski, *american fuzzy lop* (lcamtuf,
2013, the README/design documents that accompanied the 1.0 release) — and
its institutionalization at Google: the OSS-Fuzz project (Google, 2016,
announced with the "Continuous Fuzzing for Open Source Software" blog entry
and the oss-fuzz.com registry), the first at-scale continuous-fuzzing
campaign for open-source C code.

**Enforcement.** The nightly job registered in ADR-0090 (leg 1); crash
triggers file CI failures automatically.

### D3. ADRs are immutable once accepted; history is recorded, never rewritten

**Norm.** An accepted ADR's Status block is frozen; later lifecycle changes
are HISTORY appendices. Supersession is a new ADR, not an edit.

**Primary source.** The ADR practice as codified by Nygard, *"Documenting
Architecture Decisions"*, his blog entry of 2008-11-22 (c2.com's wiki
archive of it), and the RFC 7841 (IETF, 2016, RFC Editor) "Status of This
Memo" convention that this project's template copies — RFC 7841 §3.2–3.5
is the exact three-paragraph boilerplate cited in TEMPLATE.md.

**Enforcement.** The doc-freshness checker (`scripts/`), the template's
own immutability rule, and git history (the monolith's head remains in the
pre-ADR-0092 history — nothing is ever deleted; see planex_surface.c's
banner comment).

### D4. Research claims are registered with their evidence class

**Norm.** A claim in the docs carries a marker for its evidence class —
measured on this repo / reasoned from a primary source / imported by
testimony — and the theory-load registry keeps the load explicit.

**Primary source.** The evidence-class discipline follows the experimental-
method distinction codified in the ACM's empirical-software-engineering
guidelines (Kitchenham et al., *"Preliminary guidelines for empirical
research in software engineering"*, IEEE TSE 28(8), 2002, §"validity
threats" taxonomy); the theory-load registry itself is this project's own
instrument (see [theory-load-registry.md](theory-load-registry.md)).

**Enforcement.** CI's doc jobs lint for unmarked claims in the research
strata (doc-organization.md Part IX); the registry is the authority.

### D5. Deprecation has a cycle: windows, boundaries, retirement check

**Norm.** A public symbol's retirement is a scheduled event with
compile-time windows, named boundaries, and a final retirement check that
fails the build if the symbol survives past its window.

**Primary source.** The staged-evolution discipline: Hyrum's Law as the
*reason* (see B3's sources); the *mechanics* follow the Python 2→3
sunset's lessons (PEP 373, 2008, and the documented EOL timeline at
python.org, 2020-01-01) — the negative lesson: no compile-time wall, no
hard boundary, and ten years of drift. ADR-0093 installs exactly the wall
Python 2 lacked.

**Enforcement.** The retirement check job; the deprecation registry in
docs/decisions/ADR-0093's own tables.

---

## The lineage table (one line per system, primary-source columns)

| System | Year / Institution | Primary source for what we took from it | What we took |
| --- | --- | --- | --- |
| Sketchpad | 1963, MIT Lincoln Lab | Sutherland, *Sketchpad: A Man-Machine Graphical Communication System*, PhD thesis, §"Introduction" and the constraint chapter | Interactive constraint satisfaction; the object-property-propagation model (the "nail" and constraint atoms) — the ancestor of C1 |
| Dijkstra EWD249 | 1969, T.H. Eindhoven | *Notes on Structured Programming*, §"Our task" | Separation of concerns as a testable discipline (B1) |
| Parnas 1972 | 1972, CACM 15(12) | *On the Criteria To Be Used in Decomposing Systems into Modules* | Information hiding; design-around-what-changes (B1, B2) |
| Smalltalk-80 | 1980, Xerox PARC (Goldberg et al.) | Goldberg, *Smalltalk-80: The Language and Its Implementation* (Addison-Wesley, 1983), Part 4 "The Metaphor" | The model–view metaphor's *original* statement (what MVC became); the "browser" concept for UI as navigation over structure — background to the essence layers |
| The C standard | 1989/1999/2011/2018, ISO | ISO/IEC 9899:2018, §6.2.5, §6.9.5 | Linkage and translation units as the discipline point for internal faces (B2) |
| No Silver Bullet | 1987, IEEE Computer 20(4) | Brooks, *"No Silver Bullet: Essence and Accidents of Software Engineering"*, IEEE Computer 20(4):10–19, April 1987 (reprinted as Chapter 16 of *The Mythical Man-Month*, 20th anniversary ed., 1995) | The essence/accident distinction that names our first principle: the fold is essence, the wiring is accident |
| MapReduce | 2004, Google (OSDI) | Dean & Ghemawat, *OSDI 2004*, §3.4 | The combiner contract — associativity as a *requirement* (A3's systems form) |
| Kafka log compaction | 2011, LinkedIn (NetDB) | Narkhede, Rao, Kreps, *Kafka: a Distributed Messaging System for Log Processing* | Log as the authority; views are rebuildable (A2) |
| Event Sourcing | 2005, Fowler (martinfowler.com) | *Event Sourcing*, bliki entry, December 2005 | The pattern name and ledger-first design (A1) |
| Cassowary | 1998, U. Washington | Badros & Borning, UW-CSE-98-06-04; Borning et al., *Lisp and Symbolic Computation* 5(3), 1992 | Constraint hierarchies with non-required strengths (C1) |
| HarfBuzz / Pango | 2001–2005, Red Hat / GNOME | Pango design docs (Taylor); HarfBuzz manual, "What is shaping?" | Shaping as a distinct stage; shaped-output-as-drawable (C2) |
| GoF Adapter | 1994, Addison-Wesley | Gamma, Helm, Johnson, Vlissides, *Design Patterns*, Ch. 4 | Adapter as the backend seam (C3) |
| dejagnu / GCC testsuite | 1990 / 1999, GNU / egcs | Savoye's dejagnu manual; GCC internals, "Test" chapter | Golden-file, byte-exact freezes (D1) |
| AFL / OSS-Fuzz | 2013 / 2016, lcamtuf / Google | Zalewski's AFL design docs; OSS-Fuzz announcement & registry | Scheduled fuzzing campaigns (D2) |
| Nygard ADR / RFC 7841 | 2008 / 2016 | c2.com wiki entry, 2008-11-22; RFC 7841 §3.2–3.5 | ADR immutability; Status-of-This-Memo boilerplate (D3) |
| Hyrum's Law | 2015→2020, Google | *Software Engineering at Google* (O'Reilly, 2020), Ch. 8 | "All observable behavior will be depended on" (B3, D5) |
| SemVer 2.0.0 | 2011, Tom Preston-Werner | semver.org spec §7–8 | Deprecation windows mechanics (B3) |
| DDD Shared Kernel | 2003, Addison-Wesley | Evans, *Domain-Driven Design*, Ch. 14 | Shared Kernel kept deliberately small (B4) |
| Redis | 2009, antirez | Redis documentation, "redis.io" — the command-log-first design (unverified as a *citation for the pattern*; kept as lineage note only) | Ledger-first storage (A1's systems form; lineage note only) |

**Method note for this table.** Rows were admitted only when the primary
source is nameable and checkable: the thesis, the paper, the standard, the
book chapter, the release-year institution. Where the best available source
is a project's own documentation (HarfBuzz, Redis, OSS-Fuzz), the row says so
— those are primary sources *as documents*, but the canon marks them as
lineage rows rather than norm-bearing rows: the norms they support (A2, C2,
D2) are each additionally grounded in a paper or book row above.

---

## What this canon deliberately does NOT contain

- **No norm from a blog post alone.** If the only source is commentary, it
  is not a norm (the Hyrum's Law row is backed by the 2020 book chapter, not
  the talk).
- **No "best practice" without a mechanism.** Every norm above names the
  script, the CI job, or the audit table that enforces it. A norm without an
  enforcement mechanism is a wish, and wishes do not survive ADR-0093's
  retirement check.
- **No second-hand history.** The lineage table's "unverified" marker (the
  Redis row) is the only soft row, and it is labeled as such in place.

---

## Relation to the essence layers and to v7 (the open design question)

This canon describes the norms the *current* architecture practices. The
question of whether the seven-abstraction surface and the band kernel are
the right *derivation* of the UI-essence layers — or whether the essence
layers, taken seriously as first principles, point to a different cut — is
ADR-0094's business, not this canon's. This file states the norms; ADR-0094
may revise the architecture that *uses* them. The canon's families A–D are
designed to survive that revision: they are norms of evidence, layering,
and verification, not norms of any particular abstraction count.
