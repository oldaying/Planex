/*
 * cnv_adico.h — the institutional grammar of the uptake protocol:
 * the kernel's rules parsed as institutional statements (the T-W7
 * landing, ADR-0044; conv/ v0.6.0 — the ADICO layer. The KERNEL
 * CORE is unchanged from v0.4.0 and the session layer from v0.5.0:
 * this landing re-expresses the SAME law one level up — as
 * Crawford & Ostrom ADICO statements and Searle counts-as
 * declarations — so the six pre-0044 suites re-fire byte-identical.)
 *
 * Lineage: registered by the [2026-12-06 web excavation]
 * (docs/research/2026-12-06-paradigm-web-excavation.md) §7 as T-W7
 * (ADICO/Searle; arms the articulation) BEFORE it existed — the
 * ADR-0025 pattern: "One page of the uptake protocol's rules parsed
 * as institutional statements (Deontic + Or-else on OFFERs).
 * Falsifier: a protocol rule the grammar cannot parse." Armed as
 * the fourth protocol-layer item of ADR-0040's Decision 5 layer
 * mapping (the family interrogation's §8 continuation table).
 *
 * The sources:
 *
 *   Crawford & Ostrom, "A Grammar of Institutions," APSR 89(3),
 *   1995 [the ADICO syntax verified via open secondary sources,
 *   per the excavation's honesty ledger; the primary text is
 *   paywalled]: institutions share a core (A-I-C: Attributes, aIm,
 *   Conditions) and differ by what they add — shared STRATEGIES
 *   carry neither a Deontic nor an Or-else; NORMS add the Deontic
 *   (may / must / must not); RULES add both the Deontic and the
 *   Or-else (the sanction). The typology is a strictness ladder —
 *   the reading the excavation handed the malleability-vs-gates
 *   contradiction (strategies -> norms -> rules, as examples ->
 *   docs-with-gates -> machine-checked).
 *
 *   Searle, Making the Social World, OUP, 2010 [the X-counts-as-Y-
 *   in-C formula and the Declaration passage verified via SEP's
 *   page-cited quotes, per the same ledger]: constitutive rules
 *   "have the form 'X counts as Y in circumstances, C'" — the
 *   Declaration is the mechanism that "makes something the case by
 *   counting it as that." Guala's regulative-rules critique (also
 *   per SEP) is the honest boundary this landing DECIDES rather
 *   than assumes: every MOVE PERMISSION in the kernel is regulative
 *   (an ADICO statement with its or-else being the kernel's own
 *   reject), and the constitutive half is needed EXACTLY where the
 *   kernel DERIVES state — the no-setter discipline (ADR-0035's
 *   uptake-as-derived, ADR-0042's impasse-as-derived) is the
 *   counts-as form stated as an institution: a mere rule could
 *   forbid and oblige, but no rule can MAKE an uptake count as
 *   committed ground without a setter to set it.
 *
 * THE PAGE (the registration's "one page")
 * =======================================
 *
 * The uptake protocol's complete law as 17 regulative statements
 * (7 norms — the permissions, whose compliance is free — and 10
 * rules — the sanctioned obligations and prohibitions, each
 * or-else being the kernel's own observable behavior) plus 5
 * constitutive declarations (one per protocol move: every move
 * confers exactly one status function). The falsifier ("a protocol
 * rule the grammar cannot parse") is answered by the page parse
 * battery: every statement parses as a norm or a rule — none is
 * ill-formed, none is a bare strategy — and the declarations'
 * transition cover is total (every protocol-driven ground-state
 * change in a 26-step storm maps to exactly one declaration's
 * trigger event; no residual transition). Both claims stay live:
 * a kernel protocol change that outgrows the grammar breaks the
 * battery.
 *
 * The scope decision (named, not assumed): the ABI preconditions
 * (a valid topic ref, a well-formed party) are TYPE errors, not
 * institutional statements — they are T-W3's BAD_TOPIC layer, and
 * the grammar deliberately parses nothing there (an institution
 * governs positions and moves, not pointer validity).
 */

#ifndef PLANEX_CNV_ADICO_H
#define PLANEX_CNV_ADICO_H

#include <stdbool.h>
#include <stddef.h>

#include "planex/cnv.h"
#include "planex/cnv_session.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * The grammar's five components (A-D-I-C-O)
 * ============================================================ */

/* The Deontic — the modality. CNV_D_NONE is the STRATEGY marker
 * (no deontic at all): a statement with neither a deontic nor an
 * or-else parses as a shared strategy, the ladder's bottom rung. */
typedef enum cnv_deontic {
    CNV_D_NONE     = 0,
    CNV_D_MAY      = 1,
    CNV_D_MUST     = 2,
    CNV_D_MUST_NOT = 3
} cnv_deontic;

/* The Attributes — institutional POSITIONS, not parties: the
 * offerer and the non-offerer are protocol-relative roles
 * (ADRs 0041's rotation makes them positions, not names), and the
 * slot party is a policy-derived position of a fresh contested
 * state (snapshot at mismatch). */
typedef enum cnv_attr {
    CNV_A_ANY         = 0,   /* any party                            */
    CNV_A_OFFERER     = 1,   /* the current claim's offerer         */
    CNV_A_NON_OFFERER = 2,   /* the other party                      */
    CNV_A_NON_SLOT    = 3    /* everyone but a fresh contest's slot
                                owner (the deferral's addressee)     */
} cnv_attr;

/* The aIm — the action. The repair aims are content-bearing (the
 * grounds regimes: intent vs evidence); plain REPAIR is the
 * content-blind form — the slot machine's ordering instrument
 * never reads content (ADR-0042's deterministic precedence), so
 * the first-slot rule aims at the bare move. WRITE_VALUE is the
 * decoupling rule's aim (no protocol move may write a value). */
typedef enum cnv_aim {
    CNV_I_UTTER             = 0,
    CNV_I_UPTAKE            = 1,  /* demonstrate (the uptake move)    */
    CNV_I_REPAIR            = 2,  /* the content-blind repair move    */
    CNV_I_REPAIR_ANY        = 3,  /* a re-offer carrying any claim    */
    CNV_I_REPAIR_DEMONSTRATED = 4,/* a re-offer of the shown value    */
    CNV_I_WITHDRAW          = 5,
    CNV_I_WRITE_VALUE       = 6   /* the decoupling rule's aim        */
} cnv_aim;

/* The Conditions — when the statement applies. The CONTESTED_*
 * forms carry the claim type (ADR-0042's validity axis): UNDER
 * TRUTH means the truth family — the named TRUTH and every
 * unnamed claim (the open vocabulary's permissive regime). */
typedef enum cnv_when {
    CNV_C_GROUNDED            = 0,
    CNV_C_OFFERED             = 1,
    CNV_C_CONTESTED           = 2,
    CNV_C_CONTESTED_TRUTH     = 3,
    CNV_C_CONTESTED_RIGHTNESS = 4,
    CNV_C_CONTESTED_SINCERITY = 5,
    CNV_C_FRESH_CONTEST       = 6,  /* the first slot still closed    */
    CNV_C_NOT_OFFERED         = 7,  /* GROUNDED or CONTESTED         */
    CNV_C_NOT_CONTESTED       = 8,  /* GROUNDED or OFFERED           */
    CNV_C_ALWAYS              = 9
} cnv_when;

/* The Or-else — the sanction, and it is the KERNEL'S OWN
 * observable behavior (nothing is invented): REFUSED the move
 * returns CNV_ERR and nothing changes; DEFERRED the attempt is
 * deferred once, counted, and the slot passes (ADR-0041); the two
 * rejects are counted and classify CONSTRAINT (ADR-0042); CONTEST
 * is the teach-back sanction (the mismatch becomes a breakdown,
 * surprise debited); UNREPRESENTABLE is the ladder's top rung —
 * no code path exists, the violation cannot even be attempted. */
typedef enum cnv_oelse {
    CNV_O_NONE             = 0,
    CNV_O_REFUSED          = 1,
    CNV_O_DEFERRED         = 2,
    CNV_O_GROUNDS_REJECT   = 3,
    CNV_O_CLAIM_TYPE_REJECT= 4,
    CNV_O_CONTEST          = 5,
    CNV_O_UNREPRESENTABLE  = 6
} cnv_oelse;

/* One regulative institutional statement (A-D-I-C-O). */
typedef struct cnv_rule {
    cnv_attr    attribute;
    cnv_deontic deontic;
    cnv_aim     aim;
    cnv_when    when;
    cnv_oelse   or_else;
} cnv_rule;

/* The constitutive half — the counts-as declaration (X counts as
 * Y): the event is one of the five protocol moves, the status is
 * the status function the event confers. Every protocol move
 * confers exactly one status; the derived states (GROUNDED,
 * CONTESTED, the rotation) are the conferred Y — the no-setter
 * discipline as an institution. */
typedef enum cnv_status {
    CNV_Y_OPEN_OFFER = 0,  /* an open claim, the utterer its offerer */
    CNV_Y_COMMITTED = 1,  /* committed common ground (GROUNDED)      */
    CNV_Y_ROTATED   = 2,  /* the offerer role rotates to the repairer*/
    CNV_Y_RETRACTED = 3,  /* the offer is gone (GROUNDED)            */
    CNV_Y_CONTESTED = 4   /* the breakdown position, impasse derived*/
} cnv_status;

typedef struct cnv_counts {
    cnv_smove  event;    /* X: the protocol event                    */
    cnv_status status;   /* Y: the status function conferred         */
} cnv_counts;

/* ============================================================
 * The parser — the grammar, operational
 * ============================================================ */

/* The parse verdict — Ostrom's typology as a return value, plus
 * the ill-formed rejections:
 *
 *   CNV_STMT_ILL_FORMED — a statement the grammar rejects: an
 *                         out-of-vocabulary component; a sanction
 *                         with no deontic (nobody's obligation — a
 *                         category error); a sanctioned PERMISSION
 *                         (a MAY cannot be violated, so an or-else
 *                         on one is ungrammatical).
 *   CNV_STMT_STRATEGY   — A-I-C (no deontic, no or-else): the
 *                         ladder's bottom rung.
 *   CNV_STMT_NORM       — A-D-I-C (a deontic, no or-else): the
 *                         permissions live here (compliance is
 *                         free — nothing to sanction).
 *   CNV_STMT_RULE       — A-D-I-C-O (both): the sanctioned
 *                         obligations and prohibitions.
 */
typedef enum cnv_stmt_type {
    CNV_STMT_ILL_FORMED = 0,
    CNV_STMT_STRATEGY   = 1,
    CNV_STMT_NORM       = 2,
    CNV_STMT_RULE       = 3
} cnv_stmt_type;

/* Parse one regulative statement. Pure: never reads the kernel,
 * never allocates — the grammar's whole judgment is structural. */
cnv_stmt_type cnv_adico_parse(const cnv_rule* r);

/* Parse one constitutive declaration: the event must be one of
 * the five protocol moves, the status one of the five conferred
 * functions. */
bool cnv_adico_counts_ok(const cnv_counts* d);

/* ============================================================
 * The page — the uptake protocol's law, one page
 * ============================================================ */

/* The 17 regulative statements (7 norms + 10 rules, in the
 * kernel's law order). Static, immutable, deterministic. */
const cnv_rule* cnv_adico_page(void);
int             cnv_adico_page_len(void);

/* The 5 constitutive declarations (one per protocol move). */
const cnv_counts* cnv_adico_counts_table(void);
int              cnv_adico_counts_len(void);

/* ============================================================
 * The articulation — the page as readable statements
 * ============================================================ */

/* Render one regulative statement in the institutional voice
 * ("ANY PARTY MUST NOT UTTER WHILE AN OFFER IS OPEN, OR ELSE
 * ..."), or one declaration in the counts-as voice. The rendered
 * line is the registration's own claim made checkable: the page
 * renders 22 lines, each within the 79-column line discipline —
 * ONE PAGE. Writes at most n bytes incl. NUL; returns the length
 * that would have been written (snprintf discipline). TOTAL
 * (ADR-0049): an out-of-vocabulary component returns -1 (the
 * same loud negative as a NULL argument) — the bounds the
 * string-table indexing needs, not a grammatical judgment (a
 * structurally ill-formed but in-vocabulary statement still
 * renders; parse stays the grammar's only authority). */
int cnv_adico_render(const cnv_rule* r, char* buf, size_t n);
int cnv_adico_render_counts(const cnv_counts* d, char* buf, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* PLANEX_CNV_ADICO_H */
