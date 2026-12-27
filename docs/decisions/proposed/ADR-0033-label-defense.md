<!--
freshness: { owner: "oldaying", reviewed: "2026-12-04" }
-->

# ADR-0033: The label defense — a constant table at compile time, a visible failure at setup

> Filed under `decisions/proposed/` per the lifecycle. Essence Check included: this decision adds one public pure query and lands a how-to convention.

## Status of This Memo

This ADR records a decision of the Planex project. The initial status is **Proposed**. Upon acceptance, the status becomes **Accepted** and the file moves from `decisions/proposed/` to `decisions/accepted/`. The current authoritative status is in the `## HISTORY` log and the lifecycle subdirectory under which the file is filed.

Date: 2026-12-04

## When to use this decision

This decision applies to any application that compares intent payloads against region labels (`strcmp(intent->region, "…")` in closure actions and intent hooks) and to the `px_region_find_by_label` query. It governs the recommended pattern for declaring and consuming region labels.

## When NOT to use this decision

Do not apply this decision to generated or dynamic labels (a canvas app numbering its regions `shape-47` from runtime data has no constant table to declare — the defense does not fit, and the pattern is not mandatory). Do not use `px_region_find_by_label` as a per-event dispatch mechanism — it is a setup-time query (O(regions) scan); event dispatch belongs to the compile forms.

## Status

Proposed

## Context

ADR-0017's known-issues section recorded the residual of intent compilation's string-based value contract: "**Label typos fail silently at runtime.** `strcmp`-based matching in closure actions has no compile-time check. Mitigation path: a label-interning or constant-table convention in a future how-to doc; not a core API change." The essence audit's D2 finding repeated it: a typo'd label matches nothing at click time — a silent no-op for the user, an invisible bug for the developer. ISO 9241-110:2020's error-tolerance principle ("the system assists users to avoid errors" — and its spirit extends to the developer's own tooling) is violated on the developer side: the failure mode is real, unobserved, and unannounced.

The 2026-12 first-principles re-derivation (E7, error tolerance: "assist error avoidance; errors recognizable and recoverable") made the defense a named improvement candidate. The project's own mitigation path — a convention, not a core API change — is the constraint this ADR honors: the framework cannot see the app's comparisons (both sides of every strcmp are app strings), so the defense must live where the app writes them.

## Essence Check

1. **Which essence axis does this serve?** Error tolerance (E7): errors recognizable (the typo surfaces as a compile error or a setup-time NULL, never a click-time silence) and recoverable (the setup-time NULL names the exact label that failed to resolve). The tradition anchor is Hutchins, Hollan & Norman (1985), "Direct Manipulation Interfaces", *Human-Computer Interaction* 1(4), pp. 311-338 — the semantic/articulatory distance split: the region label IS the semantic layer of every compiled intent, and a typo'd label silently re-widens the semantic distance the compile step just closed. On the standard side, ISO 9241-110:2020's error-tolerance principle ("the system assists users to avoid errors" — and its spirit extends to the developer's own tooling) is violated on the developer side: the failure mode is real, unobserved, and unannounced.
2. **What is the minimal mechanism?** One public pure query (`px_region_find_by_label` — a registry scan, no graph, no allocation) + a documented convention (a label constant table shared by declaration and comparison). The framework side is one function; the app side is a pattern.
3. **What does it NOT add?** No label interning (no ID handles, no API break — the string contract of every intent value stays), no static checker script (C cannot see strcmp literals across TUs without toolchain work), no new abstraction.
4. **How is it falsifiable?** `tests/test_wheel.c` w10 pins the query (exact match, newest-wins on duplicates, NULL on typo/empty/NULL). The convention is demonstrated in `examples/scroll_list.c` (the APP_L_* table: the declaration and the comparison share macros; setup resolves all four through the query).
5. **Scope boundary?** The convention is a recommendation with a framework anchor, not a mandate — dynamic-label apps are out of scope (the When-NOT section); the pattern's enforcement is by review and example, not by the compiler.

## Decision

1. `px_region_find_by_label(const char* label)` lands as the public setup-time half: a pure registry query (newest-wins on duplicates — the z-order rule), NULL on a miss. Resolve labels ONCE at startup; a NULL at init is a VISIBLE failure naming the typo'd label, instead of a silent miss at click time.
2. The compile-time half is the documented convention (the how-to and the example): a per-app label constant table (e.g. `#define APP_L_PALETTE "palette"`) shared by the `px_region_new` declaration and every `strcmp` comparison — the declaration and the comparison cannot drift apart, because a typo'd macro is an undeclared identifier and does not compile.
3. The two halves compose into the defense: a typo'd macro against a DIFFERENT declaration string survives the compiler but dies at setup (the NULL names it); a typo'd comparison string that bypassed the table cannot exist if the table is used at all.
4. ADR-0017's known issue retires to "mitigated by convention + query, landed v0.9" — the residual (apps that ignore the convention) is documented, not hidden.

## Consequences

### Positive

- The silent-failure mode is structurally impossible for apps that follow the pattern: compile-time (the macro table) catches table typos, setup-time (the query) catches declaration drift, click-time silence is gone.
- The query is a pure registry scan — testable headless, no graph dependency, no allocation; the focus-ring precedent's discipline.
- The demo doubles as documentation: scroll_list.c's APP_L_* table is the reference form.

### Negative

- The defense is opt-in: apps that hand-type string literals keep the original failure mode. The convention is review-enforced, not compiler-enforced — an honest limit, recorded here.
- One public API (+1 leak-budget row) for what a convention alone could not deliver (the visible setup-time failure needs the query).

## Alternatives Considered

### Alternative A — label interning (declare labels once, hand out stable IDs, compare integers)

The total fix (typos become type errors). Rejected: it breaks the value contract of every intent type (the embedded label IS the serializable value — ADR-0017's whole point), forces an API break across px_region_new/px_pointer_intent/px_key_intent/px_drag_intent/px_wheel_intent, and forecloses dynamic labels. The cost is paid by every app to fix a failure mode the constant table fixes for free.

### Alternative B — a static checker script (grep labels across sources, gate the mismatches)

Toolchain-shaped, but brittle: it cannot see labels built at runtime, macros expanded across headers, or comparisons behind pointers-to-functions; and it adds a gate that fails confusingly on legitimate dynamic labels. The convention + query achieves the same visible failure with zero toolchain.

### Alternative C — do nothing (the ADR-0017 note already says "how-to, someday")

Rejected: E7 is a named criterion of the v0.9 line, the mitigation path was already sketched by the project, and the audit named the residual twice. "Someday" was the debt; this is the payment.

## Refutation Criteria

This decision is refuted if any of the following is demonstrated:

1. `px_region_find_by_label` returning a freed or non-registry region (it must answer by the live registry only — w10).
2. Newest-wins failing on duplicate labels (the z-order rule pinned by w10 must hold).
3. An app following the documented convention that STILL gets a click-time silent mismatch (the defense's whole claim — the convention table or the query is broken).

## Regression Clause

Successors inheriting this decision must keep: (a) the query pure (registry scan, no graph, no allocation); (b) newest-wins on duplicates; (c) the convention documented in the how-to with the example as the reference form; (d) the string value contract of every intent type (a successor wanting interning must first refute Alternative A's rejection in front of the whole value-contract argument).

## CAVEATS

- The convention is a recommendation; the corpus of label-comparing examples now follows it (scroll_list.c as the reference form from the start; palette_afford.c, designer_tools.c, a11y_orca_demo.c, and afford_hints_demo.c migrated in the same follow-up landing, 2026-12-05). Examples whose labels are never compared (hover_drag_interaction.c's only strcmp is a cancel-reason check, not a label match) are outside the convention's When-to-use scope by the ADR's own rule.
- `px_region_find_by_label` is O(regions) — fine at setup, wrong per event (the When-NOT section).

## Known issues

- ~~Legacy examples with hand-typed labels remain~~ Retired 2026-12-05: the four label-comparing examples migrated to the APP_L_* table (including the swatch/chip label FAMILIES — closed enumerations held as macro arrays, so a loop still serves a family while the family stays a table). The original known-issue text cited "the follow-up ledger" as the tracker — no such ledger ever existed (a citation drift of the same class the cognitive-dimensions audit's bycatch caught); the real tracking surface was and is the changelog entry that landed the migration.
- No toolchain enforcement exists or is planned (Alternative B's rejection stands until a real need appears).

## HISTORY

- 2026-12-04: Proposed. Code + test + example + how-to land together (changelog [Unreleased], v0.9 line).
- 2026-12-05: The corpus migration lands — palette_afford.c, designer_tools.c, a11y_orca_demo.c, and afford_hints_demo.c adopt the APP_L_* table (declarations, comparisons, and setup-time resolution asserts; stdout byte-identical, .expected files untouched). Known issues' first entry retired; the dangling "follow-up ledger" citation corrected in place (ADR-0004's in-place-correction precedent).

## References

- Code: [`src/hit.c` ↔ retired at 32d520f](https://github.com/oldaying/Planex/blob/32d520f/src/hit.c) (`px_region_find_by_label`), `include/planex/planex.h` (`../../../include/planex/planex.h`, in the archive tag)
- Tests: `tests/test_wheel.c` (`../../../tests/test_wheel.c`, in the archive tag) w10; `examples/scroll_list.c` (`../../../examples/scroll_list.c`, in the archive tag) (the APP_L_* reference form; `examples/palette_afford.c` (`../../../examples/palette_afford.c`, in the archive tag), `examples/designer_tools.c` (`../../../examples/designer_tools.c`, in the archive tag), `examples/a11y_orca_demo.c` (`../../../examples/a11y_orca_demo.c`, in the archive tag), and `examples/afford_hints_demo.c` (`../../../examples/afford_hints_demo.c`, in the archive tag) follow it since the 2026-12-05 corpus migration)
- ADRs: [ADR-0017](../accepted/ADR-0017-intent-compilation-promotion.md) (the known issue this retires), [ADR-0031](ADR-0031-wheel-compile-form.md) (the wheel value that carries the same contract)
- External prior art: Nielsen (1994), "Enhancing the Explanatory Power of Usability Heuristics", CHI '94, 152-158 (error prevention); ISO 9241-110:2020 (error tolerance)
