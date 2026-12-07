/*
 * cnv_adico.c — the institutional grammar of the uptake protocol:
 * the parser (Crawford & Ostrom's typology, operational), the page
 * (the kernel's protocol law as 17 ADICO statements + 5 counts-as
 * declarations), and the articulation (the renderer). ADR-0044,
 * the T-W7 landing — the web excavation's fourth registered
 * protocol-layer arm under ADR-0040's layer mapping.
 *
 * The page is DATA, and every row is backed by the kernel's own
 * behavior (the battery verifies each or-else against a runnable
 * violation script). Nothing here reads the kernel at run time:
 * the page is a static articulation of the law the kernel enforces
 * — the two meet only in the battery's asserts.
 */

#include "planex/cnv_adico.h"

#include <stdio.h>
#include <string.h>

/* ============================================================
 * The parser — the grammar, operational
 * ============================================================ */

/* The vocabulary bounds (each enum's own closed set). */
static bool attr_ok(int v)     { return v >= 0 && v <= CNV_A_NON_SLOT; }
static bool deontic_ok(int v)  { return v >= 0 && v <= CNV_D_MUST_NOT; }
static bool aim_ok(int v)      { return v >= 0 && v <= CNV_I_WRITE_VALUE; }
static bool when_ok(int v)     { return v >= 0 && v <= CNV_C_ALWAYS; }
static bool oelse_ok(int v)    { return v >= 0 && v <= CNV_O_UNREPRESENTABLE; }

cnv_stmt_type cnv_adico_parse(const cnv_rule* r)
{
    if (!r) return CNV_STMT_ILL_FORMED;

    /* g1: every component must be from the vocabulary. */
    if (!attr_ok(r->attribute) || !deontic_ok(r->deontic)
        || !aim_ok(r->aim) || !when_ok(r->when) || !oelse_ok(r->or_else))
        return CNV_STMT_ILL_FORMED;

    /* g2: the typology (Crawford & Ostrom's own): a shared
     * STRATEGY carries neither a Deontic nor an Or-else; a NORM
     * adds the Deontic; a RULE adds both. The grammar's two
     * rejections, both structural: a sanction attached to no
     * deontic is a category error (nobody is obliged, yet
     * something is sanctioned), and a sanctioned PERMISSION is
     * ungrammatical (a MAY cannot be violated, so it can carry no
     * or-else). */
    if (r->deontic == CNV_D_NONE && r->or_else != CNV_O_NONE)
        return CNV_STMT_ILL_FORMED;
    if (r->deontic == CNV_D_MAY && r->or_else != CNV_O_NONE)
        return CNV_STMT_ILL_FORMED;

    if (r->deontic == CNV_D_NONE) return CNV_STMT_STRATEGY;
    if (r->or_else == CNV_O_NONE) return CNV_STMT_NORM;
    return CNV_STMT_RULE;
}

bool cnv_adico_counts_ok(const cnv_counts* d)
{
    if (!d) return false;
    if (d->event < 0 || d->event > CNV_S_WITHDRAW) return false;
    if (d->status < 0 || d->status > CNV_Y_CONTESTED) return false;
    return true;
}

/* ============================================================
 * The page — the uptake protocol's law as institutional
 * statements (the kernel's own law, articulated; every or-else is
 * the kernel's observable behavior)
 * ============================================================ */

static const cnv_rule PAGE[] = {
    /* The seven NORMS — the permissions (compliance is free; the
     * sanctions live on the complementary rules below). */
    { CNV_A_ANY,         CNV_D_MAY,      CNV_I_UTTER,
      CNV_C_GROUNDED,   CNV_O_NONE },               /* n1: open a cycle  */
    { CNV_A_ANY,         CNV_D_MAY,      CNV_I_UTTER,
      CNV_C_CONTESTED,  CNV_O_NONE },               /* n2: the reset      */
    { CNV_A_ANY,         CNV_D_MAY,      CNV_I_UPTAKE,
      CNV_C_OFFERED,    CNV_O_NONE },               /* n3: the right to
                                                       demonstrate       */
    { CNV_A_OFFERER,     CNV_D_MAY,      CNV_I_REPAIR_ANY,
      CNV_C_CONTESTED_TRUTH, CNV_O_NONE },          /* n4: intent is the
                                                       offerer's grounds */
    { CNV_A_NON_OFFERER, CNV_D_MAY,      CNV_I_REPAIR_DEMONSTRATED,
      CNV_C_CONTESTED,  CNV_O_NONE },               /* n5: evidence is the
                                                       other's grounds   */
    { CNV_A_ANY,         CNV_D_MAY,      CNV_I_WITHDRAW,
      CNV_C_OFFERED,    CNV_O_NONE },               /* n6: early retraction*/
    { CNV_A_ANY,         CNV_D_MAY,      CNV_I_WITHDRAW,
      CNV_C_CONTESTED,  CNV_O_NONE },               /* n7: the unrepaired
                                                       exit             */

    /* The ten RULES — the sanctioned obligations and prohibitions
     * (the or-else is the kernel's own reject/sanction). */
    { CNV_A_ANY,      CNV_D_MUST_NOT, CNV_I_UTTER,
      CNV_C_OFFERED,  CNV_O_REFUSED },              /* r1: one offer at
                                                       a time           */
    { CNV_A_ANY,      CNV_D_MUST_NOT, CNV_I_UPTAKE,
      CNV_C_NOT_OFFERED, CNV_O_REFUSED },           /* r2: nothing to
                                                       take up          */
    { CNV_A_ANY,      CNV_D_MUST,     CNV_I_UPTAKE,
      CNV_C_OFFERED,  CNV_O_CONTEST },              /* r3: the teach-back
                                                       norm — the uptake
                                                       MUST demonstrate,
                                                       or else the offer
                                                       is contested     */
    { CNV_A_NON_SLOT, CNV_D_MUST_NOT, CNV_I_REPAIR,
      CNV_C_FRESH_CONTEST, CNV_O_DEFERRED },        /* r4: the first slot —
                                                       content-blind (the
                                                       ordering instrument
                                                       never reads content)*/
    { CNV_A_OFFERER,  CNV_D_MUST,     CNV_I_REPAIR_DEMONSTRATED,
      CNV_C_CONTESTED_SINCERITY, CNV_O_CLAIM_TYPE_REJECT },
                                                   /* r5: show, not say  */
    { CNV_A_NON_OFFERER, CNV_D_MUST,  CNV_I_REPAIR_DEMONSTRATED,
      CNV_C_CONTESTED, CNV_O_GROUNDS_REJECT },      /* r6: the evidence
                                                       constraint (any
                                                       claim family; r7
                                                       takes precedence
                                                       under rightness)  */
    { CNV_A_ANY,      CNV_D_MUST_NOT, CNV_I_REPAIR_ANY,
      CNV_C_CONTESTED_RIGHTNESS, CNV_O_CLAIM_TYPE_REJECT },
                                                   /* r7: rightness
                                                       resolves by
                                                       withdrawal alone  */
    { CNV_A_ANY,      CNV_D_MUST_NOT, CNV_I_WITHDRAW,
      CNV_C_GROUNDED, CNV_O_REFUSED },              /* r8: nothing to
                                                       retract          */
    { CNV_A_ANY,      CNV_D_MUST_NOT, CNV_I_WRITE_VALUE,
      CNV_C_ALWAYS,   CNV_O_UNREPRESENTABLE },      /* r9: the decoupling —
                                                       the ladder's top:
                                                       no path exists   */
    { CNV_A_ANY,      CNV_D_MUST_NOT, CNV_I_REPAIR,
      CNV_C_NOT_CONTESTED, CNV_O_REFUSED }          /* r10: repair needs a
                                                       contested state  */
};

const cnv_rule* cnv_adico_page(void) { return PAGE; }
int cnv_adico_page_len(void) { return (int)(sizeof PAGE / sizeof PAGE[0]); }

/* The five constitutive declarations — one per protocol move:
 * every move confers exactly one status function (the derived
 * states ARE the conferred Y — the no-setter discipline as an
 * institution). */
static const cnv_counts DECLS[] = {
    { CNV_S_UTTER,    CNV_Y_OPEN_OFFER },  /* c0: an utterance counts as
                                             an open claim            */
    { CNV_S_AGREE,    CNV_Y_COMMITTED },  /* c1: a matching uptake counts
                                             as committed common ground*/
    { CNV_S_REPAIR,   CNV_Y_ROTATED },    /* c2: an accepted repair counts
                                             as the repairer's claim   */
    { CNV_S_WITHDRAW, CNV_Y_RETRACTED },   /* c3: a retraction counts as
                                             the offer's end          */
    { CNV_S_CONTEST,  CNV_Y_CONTESTED }    /* c4: a mismatching uptake
                                             counts as the contested
                                             position (impasse derived)*/
};

const cnv_counts* cnv_adico_counts_table(void) { return DECLS; }
int cnv_adico_counts_len(void)
{
    return (int)(sizeof DECLS / sizeof DECLS[0]);
}

/* ============================================================
 * The articulation — the page as readable statements
 * ============================================================ */

static const char* ATTR_STR[] = {
    "ANY PARTY", "OFFERERS", "NON-OFFERERS", "NON-SLOT PARTIES"
};
static const char* DEONTIC_STR[] = {
    "", "MAY", "MUST", "MUST NOT"
};
static const char* AIM_STR[] = {
    "UTTER", "DEMONSTRATE", "REPAIR", "RE-OFFER ANY CLAIM",
    "RE-OFFER THE EVIDENCE", "RETRACT", "WRITE A VALUE"
};
static const char* WHEN_STR[] = {
    "WHEN GROUNDED", "WHEN AN OFFER IS OPEN", "WHEN CONTESTED",
    "UNDER TRUTH", "UNDER RIGHTNESS", "UNDER SINCERITY",
    "FIRST IN A FRESH CONTEST", "WITH NO OPEN OFFER",
    "OUT OF CONTESTED", ""
};
static const char* OELSE_STR[] = {
    "", " OR ELSE REFUSED", " OR ELSE DEFERRED",
    " OR ELSE GROUNDS-REJECT", " OR ELSE TYPE-REJECT",
    " OR ELSE THE OFFER IS CONTESTED", " (NO PATH EXISTS)"
};

int cnv_adico_render(const cnv_rule* r, char* buf, size_t n)
{
    if (!r || !buf || n == 0) return -1;
    /* ADR-0049: the renderer is TOTAL. The bounds check is the
     * minimum the string-table indexing needs to be safe on every
     * bit pattern — it is NOT a grammatical judgment (the parser
     * above stays the grammar's only authority: a structurally
     * ill-formed but in-vocabulary statement still renders; its
     * verdict is parse's to give). */
    if (!attr_ok(r->attribute) || !deontic_ok(r->deontic)
        || !aim_ok(r->aim) || !when_ok(r->when)
        || !oelse_ok(r->or_else))
        return -1;
    /* The institutional voice: ATTRIBUTE DEONTIC AIM [WHEN][,
     * OR-ELSE]. An always-statement drops the empty condition; the
     * unrepresentable or-else reads as the decoupling's own form
     * (no sanction clause -- no path exists to sanction). */
    int len;
    if (r->when == CNV_C_ALWAYS)
        len = snprintf(buf, n, "%s %s %s%s",
                       ATTR_STR[r->attribute], DEONTIC_STR[r->deontic],
                       AIM_STR[r->aim], OELSE_STR[r->or_else]);
    else
        len = snprintf(buf, n, "%s %s %s %s%s",
                       ATTR_STR[r->attribute], DEONTIC_STR[r->deontic],
                       AIM_STR[r->aim], WHEN_STR[r->when],
                       OELSE_STR[r->or_else]);
    return len;
}

/* The counts-as voice: X counts as Y. */
static const char* EVENT_STR[] = {
    "AN UTTERANCE", "A MATCHING UPTAKE", "A MISMATCHING UPTAKE",
    "AN ACCEPTED REPAIR", "A RETRACTION"
};
static const char* STATUS_STR[] = {
    "COUNTS AS AN OPEN CLAIM (THE UTTERER ITS OFFERER)",
    "COUNTS AS COMMITTED COMMON GROUND",
    "COUNTS AS THE REPAIRER'S OWN CLAIM (THE ROTATION)",
    "COUNTS AS THE OFFER'S END (CONTESTED EXITS READ CONSTRAINT)",
    "COUNTS AS THE CONTESTED POSITION (IMPASSE DERIVED)"
};

int cnv_adico_render_counts(const cnv_counts* d, char* buf, size_t n)
{
    if (!d || !buf || n == 0) return -1;
    /* ADR-0049: total, same bounds-only discipline — the public
     * cnv_adico_counts_ok is the vocabulary check. */
    if (!cnv_adico_counts_ok(d)) return -1;
    return snprintf(buf, n, "%s %s",
                    EVENT_STR[d->event], STATUS_STR[d->status]);
}
