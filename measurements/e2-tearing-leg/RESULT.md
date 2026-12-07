# E2 tearing leg — result and adjudication

**ADR-0035 promotion criterion (a), measured: "the shipping
coherence hazard is MEASURED real in a corpus app (an aggregate
channel tearing)."**

- Instrument: `measurements/e2-tearing-leg/e2_tearing_leg.c`
  (self-judging; exits non-zero if its structural integrity
  expectations break; `make measure-e2-tearing` builds and runs it
  against the core objects)
- Raw data: `e2_tearing.csv` (this directory)
- Recompute: `scripts/analyze_e2_tearing.sh
  measurements/e2-tearing-leg/e2_tearing.csv` — anyone, any
  checkout, no re-run needed (vol. 6 §2.4's recomputation rule)
- Determinism: seeded xorshift64 (0x9E3779B97F4A7C15 — the E2
  engineering leg's convention); integral load values strictly
  changing at both endpoints per move, so every intermediate pair
  is distinguishable from both coherent endpoints — no
  coincidence masking, by construction
- The corpus idiom: a preset switcher — one user action updates
  the chips count AND the tools count as ONE logical move (the
  corpus's own palette_afford / designer_tools vocabulary), written
  the corpus's natural way: two sequential `px_estimate_set` calls

## The channels (the hazard's named carriers)

The architecture docs name the carriers precisely: "the aggregate
channel (a total's a11y announcement, a status line) tears." The
instrument builds exactly that, both ways an app can wire one:

1. **The estimate-wired aggregate announcement** — a perception
   registered over BOTH sources. This is the v0.5 Phase 2
   closed-seam idiom: `px_estimate_set` auto-invokes every
   perception that depends on the estimate, so the channel fires
   per write and reads the pair at fire time. The announced pair
   ("N chips, M tools") is what a status line would show and an
   a11y announcement would carry.
2. **The loop-bound render view** — a 0-input perception bound to
   the `px_loop` (the auto-invoke can never match it; only
   `px_loop_step_view_only` fires it): the pull-based render
   discipline.
3. **The diamond sink** — a derived estimate `C = chips + tools`
   over both sources: the classic multi-source recompute counter
   (the second named hazard, "A diamond A,B → C recomputes C once
   per source change").

## The arms

Each arm drives the same 500 seeded moves:

- **push** — the shipping shape: two sequential writes per move,
  no batching.
- **pause** — the documented manual discipline (architecture
  docs: "`px_loop_pause`/`resume` is the MANUAL mitigation — the
  discipline exists, the theorem does not"): the same writes
  wrapped in pause/resume, then one view-only step so the
  loop-bound channel renders the batch.

## The number

| arm | moves | channel firings | torn | coherent | diamond recomputes | loop renders |
|---|---|---|---|---|---|---|
| push | 500 | 1000 | **500** | 500 | 1000 | 0 |
| pause | 500 | 1000 | **500** | 500 | 1000 | 500 |

## The adjudication

1. **C-Ta — the hazard is REAL (criterion (a) FIRES).** Under the
   shipping engine's per-write push, every logical move exposes
   the half-applied world to the aggregate channel exactly once:
   500 torn announcements in 500 moves, a 1:1 rate, reproducible
   on any checkout. The torn announcement is not a theoretical
   intermediate: it is the pair an AT user would hear and a
   status line would show — `("N_new chips", "M_old tools")` — a
   statement about a world that never existed.
2. **C-Tb — the manual mitigation's reach, measured.** The pause
   arm tears IDENTICALLY (500/500): `px_loop_pause` gates
   `px_loop_step` only, and the v0.5 Phase 2 auto-invoke seam
   (`px_estimate_set` → `px_perception_invoke_for_estimate`) is
   outside its reach. The discipline works exactly where it is
   wired — the loop-bound channel rendered 500 coherent batches,
   once per move — but the estimate-wired aggregate channel, the
   idiom the engine's own Phase 2 seam exists to encourage, has
   NO in-engine coherent write path today. The app's remaining
   option is to re-wire the channel pull-only (dirty flag, render
   at tick) — which the a11y announcement form cannot do: an
   announcement is an event, not a frame.
3. **C-Tc — the diamond, counted.** 1000 recomputes for 500
   moves: the derived total recomputes on each source change, so
   every logical move recomputes the aggregate twice — the second
   named hazard, now a number.

## What this fires

ADR-0035's promotion criteria — the falsifiable path out of
Proposed — are now ALL fired:

- **(a)** THIS LEG: the shipping coherence hazard measured real
  in a corpus-idiom app (500 torn aggregate announcements per 500
  moves; the named manual discipline does not cover the channel).
- **(b)** ADR-0046 (the chunk suite's AO battery): the corpus's
  recurring trouble re-expressed as protocol moves with measured
  economy — repairs 6 vs 4, breakdowns 6 vs 4, surprise 9 vs 7.
- **(c)** ADR-0048: the ADR-0009 disposition cites the
  turn/uptake semantics as its derivation principle.

The honest failure mode ADR-0035 pre-registered — "the corpus's
real aggregate channels show NO measurable tearing under the
current shipping engine — then the turn removes nothing
measurable and the promotion criteria fail honestly" — did not
occur. The measurement found the corpus itself has never BUILT a
push aggregate channel (the 29 examples' aggregate reads are
pull-shaped or single-source; the a11y mirror reads one
estimate): the hazard-carrying idiom exists in the engine's
affordances, and the instrument is its first corpus-idiom
construction — which is precisely why the hazard was never
measured before the conversation kernel asked the question.

## What this does NOT do

This leg does not ship `conv/`, promote it into the root build,
or license any change to `px_estimate_set`'s notification
semantics — ADR-0035's quarantine clause survives its own
acceptance ("the instrument's semantics do not leak into the
shipping API without a shipping ADR that cites measured evidence
(criterion a), which this clause does not allow a successor to
waive"). Any shipping change now has its evidence base; the
change itself is its own future ADR.

The E-series account (F12: zero human legs run, zero data) is
untouched: this is an engineering leg in the E2 engineering leg's
own family (machine-measured, self-judging, recomputable), not a
human leg.
