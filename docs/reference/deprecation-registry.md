# Deprecation Registry

> **Applies to**: v0.4 → v4 onward. Single canonical registry for deprecated or removed APIs.
>
> **Companion documents**: [`leak-budgets.md`](../concepts/canonical/leak-budgets.md) — quantitative L2 leak audit (abstraction-eroding); this registry records API-level retirements that the leak audit triggered. [`abstraction-form.md`](../concepts/canonical/abstraction-form.md) — Prerequisite 2 (orthogonal separability) and Prerequisite 3 (falsifiability); every entry below retires an abstraction-eroding leak that violates one or both prerequisites.
>
> **Research basis**: Linux kernel `Documentation/process/deprecated.rst` — <https://github.com/torvalds/linux/blob/master/Documentation/process/deprecated.rst>. The Linux registry is a single alphabetized file, each entry has name + replacement + rationale. Planex uses the same shape, extended with the ADR that decided the deprecation (Planex ADRs are more central to project decisions than Linux commits, so the ADR column is mandatory).

---

## Purpose

This document is the single source of truth for APIs that have been deprecated or removed. It exists for two reasons:

1. **Reader lookup** — a user encountering `px_closure_get_status` in old example code can look here to find the replacement and the ADR that decided the deprecation or removal.
2. **Falsifier for retire discipline** — the registry grows monotonically. A retire that does not appear here is an incomplete retire; CI can flag any `git rm` of a public symbol whose name is not in this registry. (CI hook is the same shape as the auto-generated ADR index in `scripts/gen_adr_index.sh` — see Part VI of [`doc-organization.md`](../doc-organization.md).)

The registry does NOT track:

- **Internal helper functions** (`px_*_internal_*`, static functions) — these are not public API and their lifecycle is governed by the leak budget, not by ADR.
- **L1 leaks (host tax)** — platform-specific includes in cross-platform headers are L1 leaks, tracked in `leak-budgets.md` Section "L1 audit". This registry is L2-only (abstraction-eroding).
- **v0.4 → v4 migration mechanics** — the v4 ABI break is a one-time event recorded in ADR-0012 Finding 3. The deprecation registry records its individual API-level retirements, not the break itself.

---

## Distinction: "deprecated" vs "diagnostic seam" vs "removed"

The registry distinguishes three states, mirroring the ADR lifecycle states (`decisions/{proposed,accepted,deferred,deprecated,superseded}/`):

| State | Meaning | Future action |
|-------|---------|----------------|
| **deprecated** | API still callable in current version; will be removed in a future version. | Track for removal; update examples to use replacement; remove at named version boundary. |
| **removed** | API no longer exists in current version. Migration path documented. | No future action; entry retained for historical lookup. |
| **diagnostic seam** | API is permanent, exists for testing/debugging only. Not on the deprecation path. | No future action; documented here to prevent well-intentioned "cleanup" PRs from removing it. |

The distinction matters: a "deprecated" API will eventually be removed; a "diagnostic seam" is permanent. The registry is the canonical place to record this distinction so that a contributor opening a PR to "remove dead code" can be pointed at the registry entry that justifies the API's continued existence.

---

## API support classes (ADR-0093, the deprecation-cycle system)

Every public symbol in `planex.h` belongs to exactly one of three
classes — the SQLite three-class shape (Stable / Experimental /
Deprecated), made normative here:

| Class | Meaning | Compatibility promise |
|-------|---------|----------------------|
| **Stable** | The default class. Anything not otherwise marked. | Call-site compatibility across minor versions; breaking changes only at a major boundary (v1.0), with an ADR and a registry entry. |
| **Experimental** | Marked `@experimental` in the header comment. New surfaces during their first minor version (e.g. a fresh ADR-00xx surface between two tags). | May change shape or retire WITHOUT a deprecation window — but retirement still writes a registry entry (the reader-lookup purpose holds even when no window was promised). |
| **Deprecated** | Every registry row with status `deprecated`, mirrored by a `PX_DEPRECATED(...)` compile-time warning on the declaration (ADR-0093). | Callable through the window; removal ONLY at the row's registered boundary. | <!-- enum-allow: archived-surface identifier (the registry records retired APIs; ADR-0098) -->

### The removal window (the wolfSSL discipline)

A `deprecated` row MUST carry a named removal boundary in the
"Deprecated / removed when" column — an open-ended "future version"
is not acceptable (wolfSSL's CyaSSL→wolfSSL compatibility layer is
the precedent: announced 2015, removed 5.6.4 in 2023 — an explicit
horizon, not a vague promise). Until that boundary lands the API
stays callable AND warning-marked; at the boundary the symbol is
deleted, the registry row flips to `removed`, and the changelog
entry names the migration. Boundaries already registered:

- `px_closure_bind_graph` — deprecated v0.7; **removal at v1.0**
  (the ABI-stability boundary is where the last ordering-dependent
  call shape must die).
- `px_closure_get_status` — deprecated in the v4 design; **removal
  at the v4 ABI break** (when the perlocution accessor ships as the
  replacement, in the same release).

The window is enforced mechanically: the compile-time warning (in
`planex.h` since ADR-0093) makes every out-of-tree call site speak
up at build time, and the retirement check (below) makes the
boundary event itself gated.

## Registry

| API | Status | Deprecated / removed when | Replacement | Rationale | ADR |
|-----|--------|---------------------------|-------------|----------|-----|
| **The whole legacy line — the seven-abstraction face + the band kernel** (`planex.h`'s 194 `px_*` symbols, `tape_kernel.h`'s `px_tape_*` face, `src/act\|meaning\|present`, the 41 suites, the 33 legacy examples, the classic arm) | removed | v0.11.0 (ADR-0098; the owner-ordered greenfield adoption — the compressed cycle is honest because the Stage-0 record shows zero out-of-tree consumers) | The world kernel ([world.h](../../include/planex/world.h), ~40 functions, eight laws) — UPGRADING.md's v0.11 entry maps the vocabulary; the archived tree lives at tag `legacy-band-kernel-2026-12-28` | Two public faces cannot coexist under a claims-equal-reality discipline: the README's first line says the kernel is world, and every window/backend capability the legacy line carried is registered as the backend-absorption leg's future work, absorbed from the archive tag. | [ADR-0098](../decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md) |
| `px_closure_get_status(c)` | removed | v0.11.0 (window closed with the face that carried it — ADR-0098; originally deprecated in the v4 design) | (none — the accessor's distinction retired with the Closure abstraction itself; the world trace readout is the successor mechanism) | Operational status was perlocutionary, not illocutionary — an L2 leak across the Closure/Perlocution boundary. The v4 replacement never shipped; the whole face left at v0.11.0. | [ADR-0012](../decisions/accepted/ADR-0012-v4-orthogonality-pressure-test-four-findings.md) Finding 3, [ADR-0098](../decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md) | <!-- enum-allow: archived-surface identifier (ADR-0098) -->
| `px__perception_clear_all_caches()` | removed | v0.10.3 (ADR-0094; retired on landing — inherited from the pre-split monolith, zero call sites in the 41-suite + examples audit) | `px__perception_clear_cache(p)` per bound perception, or `px_loop`'s own cache discipline | Inherited dead code: exported by the monolith, never declared in any header, never called. First exercise of the ADR-0093 cycle on an internal face — the nm-diff CI job is the enforcement that it stays out. | [ADR-0094](../decisions/proposed/ADR-0094-first-principles-three-plane-v7.md) |
| `px_perception_invoke_all()` | diagnostic seam | n/a (v0.5 retire of L2 leak) | (kept for testing/debugging) | Phase 2 auto-invocation landed in v0.5 (closing the L2 leak where Perception was a no-op that callers had to invoke manually). The manual invoke functions remain as a diagnostic seam: tests and debugging benefit from being able to trigger Perception outside the auto-invocation path. Removing them would break tests without cleaning up any abstraction-eroding leak. | [ADR-0013](../decisions/accepted/ADR-0013-v05-leak-budget-retire.md) |
| `px_perception_invoke_single(...)` | diagnostic seam | n/a | (kept) | Same as above. | [ADR-0013](../decisions/accepted/ADR-0013-v05-leak-budget-retire.md) |
| `px_perception_invoke_for_estimate(e)` | diagnostic seam | n/a | (kept) | Same as above. | [ADR-0013](../decisions/accepted/ADR-0013-v05-leak-budget-retire.md) |
| `v6_*` / `V6*` kernel-face family (`v6_tape_fold`, `V6Entry`, `V6_PHYSICS`, `v6_p_*`, … — 491 sites in 16 files) | removed | ADR-0096 (renamed in place; the kernel face is not `planex.h`'s Stable class — the Experimental class permits shape change without a window, and the retirement still registers here for reader lookup) | `px_tape_*` / `PXTape*` / `PX_TAPE_*` (the ordered sed is in UPGRADING.md's Unreleased entry) | The prefix was collision avoidance against the quarantined `conv/tape/c` differential leg (the header's own comment said so); ADR-0058 retired that leg, the reason died, and the prefix shipped anyway. | [ADR-0096](../decisions/proposed/ADR-0096-functional-names-retire-version-stamped-identifiers.md) | <!-- enum-allow: archived-surface identifier (the registry records retired APIs; ADR-0098) -->
| `px_closure_bind_graph(c, g)` | removed | v0.11.0 (window closed with the face that carried it — ADR-0098; deprecated since v0.7, removal candidate had been v1.0) | `world_commit`'s justification list (the ordering dependency the two-call form could not enforce is unwritable when the only mutation gate takes its citations atomically) | The two-call form had an ordering dependency the C type system cannot enforce — retired by constructor shape at v0.7, retired with the face at v0.11.0. | [ADR-0019](../decisions/accepted/ADR-0019-v07-leak-budget-retire.md), [ADR-0098](../decisions/proposed/ADR-0098-removal-leg-legacy-line-retires.md) | <!-- enum-allow: archived-surface identifier (ADR-0098) -->

---

## Maintenance protocol

When retiring an API:

1. Add a row to the registry in the same PR that removes the API. The retirement check (`scripts/check_deprecation_registry.sh`, ADR-0093 — the hook this document promised as "planned" since its first draft) verifies that any removal of a public symbol from `planex.h` has a corresponding registry row.
2. Cross-reference the ADR that decided the retirement in the "ADR" column.
3. If the retirement is a *deprecation* (not a removal), the entry's status is "deprecated", the declaration in `planex.h` gets `PX_DEPRECATED(...)` (the compile-time face of the window, ADR-0093), and the "removed when" column names the removal boundary (the window discipline above). <!-- enum-allow: archived-surface identifier (the registry records retired APIs; ADR-0098) -->
4. If the retirement is a *diagnostic seam* (API kept for testing/debugging), document the rationale explicitly. Future contributors will read this column before opening a "cleanup" PR.

The registry is monotonic — entries are never deleted. A "deprecated" entry transitions to "removed" when the API is finally removed, but the entry itself persists for historical lookup. This mirrors the ADR lifecycle (`superseded/` retains the superseded ADR rather than deleting it).

---

## References

- Linux kernel `Documentation/process/deprecated.rst` — <https://github.com/torvalds/linux/blob/master/Documentation/process/deprecated.rst>
- [`leak-budgets.md`](../concepts/canonical/leak-budgets.md) — L1/L2 audit mechanism
- [`abstraction-form.md`](../concepts/canonical/abstraction-form.md) — Prerequisites 2 and 3 that every retirement here addresses
- [ADR-0012](../decisions/accepted/ADR-0012-v4-orthogonality-pressure-test-four-findings.md) — the v4 orthogonality pressure test whose Finding 3 produced the registry's first entry
- [ADR-0013](../decisions/accepted/ADR-0013-v05-leak-budget-retire.md) — the v0.5 leak-budget retire that produced the diagnostic-seam entries
