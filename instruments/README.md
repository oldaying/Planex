# instruments/ — the research wing

The research instruments live under `instruments/<lineage>/<role>/`
(ADR-0063's naming law). The directory names answer the two questions
a reader asks first — WHICH research line, and WHAT the layer does in
that line's differential — without opening any ADR. The product tree
(src/, include/, examples/, tests/) and the shared infrastructure
(docs/, scripts/) stay at the root.

## The intent-flow line (ADR-0025 → ADR-0026..0028)

| Directory | Role in the differential | Governing ADR | CI payload |
|---|---|---|---|
| `instruments/intentflow/baseline/` | The frozen reference arm — the ifl_ intent-flow vertical slice, frozen at its measured numbers; the arm later derivations must match. (The CLASSIC control arm — `app/classic_arm.c`, which called the legacy `px_*` face — was removed by ADR-0098 with the face it called; the recorded differential data stays in `observations/`.) | ADR-0025 | two suites + the slice arm + the E2 engineering leg, every push |
| `instruments/intentflow/derivation/` | The derived arm — the promoted if5_ core (14 modules: cut algebra, semantic tree, schedule…), frozen against its own ADRs; **extend, never alter** | ADR-0026, ADR-0027, ADR-0028 | eight suites + the differential MASTER GATE (vs baseline) + the R3 client's golden byte-compares |
| `instruments/intentflow/observations/` | The recorded data — the E-series commissioning legs' CSVs and RESULTs; append-only | ADR-0028 F12 | the e-series account gate reads it, every push |

## Path mapping (old → new, registered by ADR-0063)

| Old path (ADR-0062 and earlier) | New path | Era |
|---|---|---|
| `slice/` | `instruments/intentflow/baseline/` | pre-0062 root → 0062 instruments/ → 0063 functional |
| `v5/` | `instruments/intentflow/derivation/` | same |
| `measurements/` | `instruments/intentflow/observations/` | same |

Old paths appear in git history and in ADR prose (which is immutable
history); this table is the standing resolver.

## The naming law (survives generations)

1. **Lineage + role, never generation ordinals**: `v4`, `v5`, `v6`
   never appear in paths — a generation is an ADR-level event (the ADR
   number already records it). The root's own history retired every vN
   that ever reached the tree (v4 deleted by ADR-0057, v6 dissolved
   by ADR-0056, conv retired by ADR-0058).
2. **A new research instrument lands under**
   `instruments/<lineage>/<role>/`, never as a new top-level directory
   (ADR-0062's rule, refined by ADR-0063).
3. **Frozen arms are frozen**: the baseline's and derivation's bytes
   change only through their own ADRs; the differential gates enforce
   this on every push.
