# ADR-0084: loop-level replay becomes the recorded intent stream — L4's open half closes

## Status

Proposed (v0.10.3)

## Context

L4 (limitations) registered the open half: `px_loop_replay` shipped
(v0.4 era), but it re-triggered every entry with
`px_closure_last_intent` — the closure's LAST payload, applied to
ALL entries. Replaying a recorded A,B,C actually executed C,C,C.
The roadmap's abstraction #5 claim ("auditable + replayable") was
half-true, and the Intent-as-value claim's *full round-trip* half
remained open. The gap was surfaced by the user's "继续做好核心
内容" (keep building the core): among open items, this is the one on
the seven-abstraction surface itself — a claim the docs make that
the code did not yet honor.

## Decision

A private payload-capture ring, parallel to the audit ring:

1. `struct px_loop` gains two module-private arrays —
   `cap_data[PX_LOOP_AUDIT_CAPACITY]` / `cap_size[...]` — indexed
   IDENTICALLY to audit entries (same slot index; the entry
   `audit_push` writes lives at `audit_head`, and the step captures
   the payload at that same index).
2. `px_loop_step` copies the trigger payload at trigger time
   (`cap_store`); view-only steps store NULL (and release any stale
   capture a ring overwrite would orphan).
3. `px_loop_replay` reads each entry's capture
   (`cap_read_recent`, chronological order) and re-triggers with
   THAT entry's payload — replaying A,B,C now runs A,B,C. View-only
   entries replay as view-only.
4. `px_loop_audit_clear` and `px_loop_free` release the ring —
   no leaks by construction.

The public ABI is unchanged: `px_loop_audit_entry` carries no new
fields; the capture ring is an implementation detail behind the
existing `px_loop_replay(loop, n)` signature.

## Alternatives Considered

1. **Store payloads in `px_loop_audit_entry` itself.** Rejected:
   that entry is a public ABI struct embedded by callers
   (`px_loop_audit_get` copies it out); growing it by
   pointer+size (and a free discipline on it) makes every caller's
   copy a liability. The side ring keeps the public face frozen.
2. **Re-trigger with `px_closure_last_intent` (the shipping form).
   Kept as the REJECTED predecessor — the falsifier leg e4 is
   designed so this form fails by construction (+300 vs +111).
3. **A general time-travel journal (all Estimate writes).** Out of
   scope here: that is the tape stratum's domain (entries/cursor);
   the loop layer's replay is about intent streams, the layer's own
   contract. Registered as a successor question for the tape layer.

## Consequences

- Replays are now deterministic w.r.t. payloads: the same audit
  ring replays the same stream, independent of what the closure
  did in the meantime (the pre-fix form was sensitive to any
  trigger between recording and replay).
- Memory: one payload copy per live audit slot (freed on ring
  overwrite, clear, and free). For 16-byte intents on a full
  1024-ring: 16 KB alongside the existing 1024-entry audit ring —
  bounded by construction.
- The closure's `last_intent` remains what it was (the LAST
  trigger); only the loop's replay semantics change.

## Validation

`tests/test_feedback.c` e4–e7 (18/18 with e1–e3/f3 unchanged):
- e4: distinct payloads 1/10/100 — replay adds 111 again; the
  pre-fix form adds 300 and fails by construction.
- e5: NULL-then-value — a NULL step replays as NULL (default +1),
  not borrowing the later value.
- e6: interleaved view-only — mixed entries route correctly
  (2 triggers with own payloads + 1 manual perception).
- e7: ring past capacity — 1100 steps; the retained 1024 replay
  with their own payloads; exact-sum assertion pins the overwrite
  path; audit_clear releases the ring.

## Refutation Criteria

This decision is wrong if: a replayed entry ever receives a payload
other than its own capture (e4/e5 pin this); a view-only entry
ever triggers a closure on replay (e6); a ring overwrite leaks the
displaced capture (valgrind on the e7 path — the legs' assertion
structure pins the accounting; a leak check is registered for the
next CI pass); or two replays of the same ring diverge.

## Regression Clause

A successor may change the capture ring's storage (e.g., a compact
arena) but must keep: per-entry payload identity on replay,
chronological order, view-only routing, and the release discipline
(overwrite/clear/free). The e4–e7 legs must pass unmodified.

## CAVEATS

The capture ring stores one copy per live audit slot — a loop that
steps with very large payloads (MB-scale) holds up to
capacity × payload-size in captures. The audit ring is 1024 slots;
for such workloads the right dial is a smaller audit capacity or a
payload cap — registered, not shipped. Replay does NOT re-run the
perception for triggered entries' auto-invoke (unchanged from
v0.4: trigger → action → estimate_set → auto-invoke fires the
dependent perceptions; the bound perception's cache is cleared per
iteration).

## Known issues

1. No valgrind leg yet in this suite (the e7 accounting pins the
   sums; the leak check is registered for the next CI pass).
2. Capture cost: one malloc per payload-carrying step (the ring
   slot frees the old capture first). A small-object arena would
   amortize this — successor question, not needed at current scale.

## HISTORY

- 2026-12-13: proposed (ninth surface; the core-content line —
  L4's open half on the seven-abstraction surface).

## References

- docs/concepts/state/limitations.md §L4 — the open half this closes.
- docs/concepts/state/roadmap-matrix.md — abstraction #5 row
  (the "auditable + replayable" claim now fully honored).
- ADR-0008 (accepted) — px_loop's original promotion; the replay
  contract this inherits and completes.

## Paradigm Check

### P1. No re-assignment: the loop layer's replay contract was registered with the abstraction (ADR-0008); this closes it in place, no layer moved.
### P2. No new platform escape: capture ring is pure heap discipline behind an unchanged public signature; runs headless, WM, X11 alike.
### P3. Every rung is the same code; the new legs are semantic (payload identity, NULL routing, view-only routing, overwrite accounting).
### P4. The invariants: per-entry payload identity, chronological order, view-only routing, release discipline — each has a dedicated leg.
### P5. Trade-off: public-entry storage vs side ring. Side ring won (frozen ABI); the cost is a second array pair — documented in CAVEATS.
### P6. Falsifiable: the Refutation Criteria name the shapes; e4–e7 are the standing guards (e4 fails the pre-fix form by construction).
### P7. Claims loop-level recorded-stream replay; explicitly NOT a general time-travel journal (tape stratum's domain, named as successor), NOT a payload-size cap, NOT a valgrind pass yet.
