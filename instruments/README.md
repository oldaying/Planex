# instruments/ — the research wing

One parent for the project's three research strata (ADR-0062; the
move was `git mv` — every file's history and bytes are preserved).
The product tree (src/, include/, examples/, tests/) and the shared
infrastructure (docs/, scripts/) stay at the root; everything that
is a measurement instrument lives here.

| Stratum | What it is | Governing ADR | CI payload |
|---|---|---|---|
| `slice/` | The frozen intent-flow vertical slice (ifl_) — the differential's reference arm; **frozen: do not touch** | ADR-0025 | two suites + both arms + the E2 engineering leg run on every push |
| `v5/` | The promoted if5_ derivation — the differential's production arm; **extend, never alter** | ADR-0026..0028 | eight suites incl. the differential MASTER GATE + the golden byte-compares |
| `measurements/` | Append-only recorded measurement data + the E-series commissioning runbook | ADR-0028 F12 | the e-series account gate reads it on every push |

**The one rule**: a new research instrument lands under
`instruments/<name>/`, never as a new top-level directory. The root
directory's product/instrument boundary is enforced by this
convention and by ADR-0062's refutation criterion 5.
