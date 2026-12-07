/*
 * cnv_session.h — the session-typed uptake protocol: the kernel's
 * protocol law re-expressed as a TYPE (the T-W3 landing, ADR-0043;
 * conv/ v0.5.0 — the session layer. The KERNEL CORE is unchanged
 * from v0.4.0: this landing adds an independent typed view over the
 * existing protocol, so the five pre-0043 suites re-fire
 * byte-identical — the compatibility proof at its strongest form,
 * zero kernel changes.)
 *
 * Lineage: registered by the [2026-12-06 web excavation]
 * (docs/research/2026-12-06-paradigm-web-excavation.md) §7 as T-W3
 * (session types; arms C3) BEFORE it existed — the ADR-0025 pattern:
 * "Type the uptake protocol — OFFER as branch (&), UPTAKE as the
 * dual selection (⊕) — with a negative-case type-check suite.
 * Falsifier: a legal protocol the types reject, or an illegal one
 * they accept." Armed as the third protocol-layer item of ADR-0040's
 * Decision 5 layer mapping (the family interrogation's §8
 * continuation table).
 *
 * The sources: Honda, "Types for Dyadic Interaction" (CONCUR 1993);
 * Honda, Kubo & Vasconcelos, "A Two-Process Calculus of Multiparty
 * Session Types" (ESOP 1998) — the primitives send (!), receive (?),
 * branch (&), selection (⊕), recursion (rec), termination (end), and
 * the DUALITY rule: what one endpoint sends, the other receives, in
 * order, or the session does not type-check.
 *
 * THE SESSION TYPE (the canonical form)
 * =====================================
 *
 * The uptake protocol of one topic, in the classic notation, as a
 * two-endpoint session between the OFFERER (O) and the TAKER (T) —
 * the roles are assigned at the offer (whoever utters is O for that
 * cycle) and rotate on an accepted other-repair (ADR-0041):
 *
 *   O = µX. !utter. &{            ← the offer presents a branch: the
 *              agree:  X,           next move is the TAKER's
 *              contest: µY. &{                (the repair cycle)
 *                  repair: X,        ← re-offer: X with the roles
 *                  withdraw: end      possibly rotated (the other
 *              }                       repaired -> they are O now)
 *   T = µX. ?utter. ⊕{            ← the dual selection: the taker
 *              agree:  X,             DEMONSTRATES, and the value
 *              contest: µY. ⊕{         arithmetic decides which
 *                  repair: X,            label fired — never an
 *                  withdraw: end           assertion (teach-back)
 *              }
 *
 * The instrument types the SEQUENCING layer only (which move class
 * is offered to whom in which state). The VALUE layer — the uptake
 * arithmetic (demonstrated == claimed?), the grounds (an
 * other-repair's new claim == the demonstrated value), the
 * sincerity binding — stays the KERNEL's, at run time. Session types
 * type-check communication structure, not data; the boundary is
 * named in ADR-0043's AE battery and is visible in the reason
 * vocabulary below (two codes exist that ONLY the value layer can
 * produce).
 *
 * The canonical type vs classic duality — the measured divergence
 * ==================================================================
 *
 * The kernel's law (ADR-0035/0041/0042) is party-blind at exactly
 * the places classic Honda duality is not: uptake has no party
 * parameter (the offerer may answer their own offer), withdraw has
 * none (the taker may retract), an utter on a CONTESTED topic
 * resets the cycle (either party, the takeover), and an other-repair
 * rotates the roles. The CANONICAL configuration types the kernel's
 * law as it stands — the beyond-duality reading (the multiparty
 * session line: repair is a sanctioned role-swap, not an untyped
 * escape; party-blind steps are shared branches). The STRICT_DUAL
 * configuration is the classic reading (uptake = the taker's
 * selection, withdraw = the offerer's move, no reset, no swap), kept
 * public and measured — the registered tension made countable: the
 * AC battery pins EXACTLY FOUR divergence classes (D1–D4), each
 * kernel-legal and canonical-typed and strict-rejected. Classic
 * duality alone cannot type this protocol; that is a finding of
 * this landing, not a defect of the sources.
 *
 * The falsifier stays live: a kernel-legal script the canonical type
 * rejects, or a kernel-illegal one it accepts (beyond the four named
 * classes), breaks the AA/AB agreement and fires the registration.
 */

#ifndef PLANEX_CNV_SESSION_H
#define PLANEX_CNV_SESSION_H

#include <stdbool.h>
#include <stdint.h>

#include "planex/cnv.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================
 * The script alphabet — the five typed protocol events
 * ============================================================ */

/*   CNV_S_UTTER   — the offer: the branch presentation (party
 *                  becomes the claim's offerer for this cycle).
 *   CNV_S_AGREE   — the selecting uptake that grounds (the value
 *                  layer must confirm: demonstrated == claimed).
 *   CNV_S_CONTEST — the selecting uptake that contests (the value
 *                  layer must confirm: demonstrated != claimed).
 *   CNV_S_REPAIR  — the sanctioned deviation: the re-offer (carries
 *                  the same claim TYPE across the repair cycle).
 *   CNV_S_WITHDRAW— the termination: the retraction (OFFERED or
 *                  CONTESTED -> GROUNDED, value untouched).
 */
typedef enum cnv_smove {
    CNV_S_UTTER    = 0,
    CNV_S_AGREE    = 1,
    CNV_S_CONTEST  = 2,
    CNV_S_REPAIR   = 3,
    CNV_S_WITHDRAW = 4
} cnv_smove;

/* ============================================================
 * A typed script step
 * ============================================================ */

/* The TYPE layer reads: move, party, topic, claim (the offer's
 * validity type — RIGHTNESS removes the contested state's repair
 * branch at the type level; the vocabulary is OPEN, an unnamed
 * claim behaves permissively as the truth regime, mirroring
 * cnv_utter_typed). The VALUE layer reads: claimed and demonstrated
 * — the payloads, consumed ONLY by the runner when it drives the
 * kernel; the checker never reads a payload value (a session type
 * types-checks structure, not data).
 *
 * AGREE/CONTEST carry the selecting party for the TYPE layer (the
 * strict config's duality reads it); the kernel's uptake has no
 * party form, so the RUNNER ignores it for those moves. */
typedef struct cnv_sstep {
    cnv_smove    move;
    cnv_party    party;
    int          topic;
    cnv_validity claim;
    int64_t      claimed;        /* value layer: utter/repair payload */
    int64_t      demonstrated;   /* value layer: uptake payload      */
} cnv_sstep;

/* ============================================================
 * The rejection vocabulary — the static-rejection reasons
 * ============================================================ */

/* The first eight are TYPE-layer (sequencing) reasons — the
 * checker produces them and the runner mirrors them. The last two
 * are VALUE-layer reasons — ONLY the runner produces them (the
 * kernel's own run-time checks; the checker is structurally silent
 * there, the two-layer boundary made visible in the enum). */
typedef enum cnv_serr {
    CNV_SES_OK                = 0,  /* accepted                          */
    CNV_SES_ERR_BAD_TOPIC     = 1,  /* no such topic (or a malformed
                                       party on a party-carrying move —
                                       the kernel's own reject, mapped
                                       to the closest code; the battery
                                       never scripts it)                */
    CNV_SES_ERR_OFFER_OPEN    = 2,  /* utter while an offer is open      */
    CNV_SES_ERR_NO_OFFER      = 3,  /* uptake/withdraw, nothing open    */
    CNV_SES_ERR_NOT_CONTESTED = 4,  /* repair, no contested state       */
    CNV_SES_ERR_SLOT          = 5,  /* the first repair slot is
                                       another party's (the deferral —
                                       ADR-0041; a priced reject: the
                                       session still ADVANCES the slot
                                       pass, mirroring the kernel)     */
    CNV_SES_ERR_CLAIM_TYPE    = 6,  /* a RIGHTNESS contest's repair
                                       branch is not offered (the
                                       claim type removes it — the
                                       type-level bite)                 */
    CNV_SES_ERR_DUALITY       = 7,  /* strict-dual only: the move
                                       belongs to the other role (the
                                       four classes D1–D4)             */
    CNV_SES_ERR_GROUNDS       = 8,  /* VALUE layer only: the kernel
                                       rejected a structurally legal
                                       repair on grounds (an other-repair
                                       without the demonstrated value; a
                                       sincerity self-repair without it) */
    CNV_SES_ERR_LABEL         = 9   /* VALUE layer only: the script's
                                       AGREE/CONTEST label disagreed
                                       with the uptake arithmetic     */
} cnv_serr;

/* ============================================================
 * The type configuration — two readings of the same protocol
 * ============================================================ */

/*   CNV_SES_CANONICAL   — the kernel's law as a session type (the
 *                         beyond-duality reading: party-blind uptake
 *                         and withdraw as shared branches, the
 *                         contested reset, the role-rotating repair).
 *   CNV_SES_STRICT_DUAL — classic Honda duality (uptake = the taker's
 *                         selection, withdraw = the offerer's move,
 *                         no reset from CONTESTED, no role-swap
 *                         repair). A RESEARCH LINE, not the kernel's
 *                         law: it rejects the four kernel-legal
 *                         classes the AC battery measures. Pinned to
 *                         the SELF_FIRST repair order (under
 *                         OTHER_FIRST the classic reading and the
 *                         kernel's slot law collide on every fresh
 *                         contested state — the crossed class is
 *                         named in ADR-0043's CAVEATS, not scripted).
 */
typedef enum cnv_sconfig {
    CNV_SES_CANONICAL   = 0,
    CNV_SES_STRICT_DUAL = 1
} cnv_sconfig;

/* ============================================================
 * The session checker — an independent implementation of the law
 * ============================================================ */

/* The per-topic session state the TYPE layer derives — a mirror of
 * the kernel's own protocol state, built from the same event stream
 * but maintained by a separate implementation that never reads the
 * kernel (the epoch suite's cross-validation pattern, applied to the
 * protocol law: two independent implementations of one law, agreeing
 * on every battery script — the AA battery asserts the agreement
 * state-by-state). */
typedef struct cnv_ses_topic {
    cnv_ground    ground;     /* GROUNDED / OFFERED / CONTESTED      */
    cnv_party     offerer;    /* the current/last claim's offerer     */
    cnv_validity  claim;      /* the current/last claim's type        */
    bool          slot_open;  /* the deferral already passed          */
    cnv_party     slot_party; /* the snapshot at mismatch            */
} cnv_ses_topic;

typedef struct cnv_session {
    int              n_topics;   /* 0..CNV_MAX_REFS (clamped)       */
    cnv_sconfig      config;
    cnv_repair_order order;      /* the slot policy the types check  */
    cnv_ses_topic    t[CNV_MAX_REFS];
} cnv_session;

/* Initialize a checker for a world of n_topics topics under the
 * given configuration and repair order. Zero value is the canonical
 * start state for every topic (GROUNDED, party A as the last
 * offerer, a TRUTH claim — the kernel's own start). */
void cnv_session_init(cnv_session* s, int n_topics,
                      cnv_sconfig config, cnv_repair_order order);

/* Check ONE step against the session type. Returns CNV_SES_OK and
 * advances the topic's session state, or returns the reason and
 * leaves the state where the kernel's law leaves it (the SLOT
 * deferral is the one reject that ADVANCES state — the pass of the
 * slot — mirroring cnv_repair_as's counted deferral). The reject
 * names the offending step; the caller holds the index. */
cnv_serr cnv_session_step(cnv_session* s, const cnv_sstep* step);

/* Check a whole script. Returns the number of steps accepted (n
 * on full acceptance; else the FIRST rejected step's index) and
 * sets *err to the reason (CNV_SES_OK on full acceptance). The
 * session state after the call is wherever the law left it — a
 * rejected deferral passes the slot, so a caller may continue
 * stepping from there (the AB battery does exactly this). */
int cnv_session_check(cnv_session* s, const cnv_sstep* script,
                      int n, cnv_serr* err);

/* The state-level mover question, PURE — the duality battery's
 * surface: is `move` offered to `party` in ground state `g` (with
 * the contested claim type `v` and the current `offerer`) under
 * `config`? This is the BRANCH TABLE of the two readings (the
 * per-party projection of the type); the SLOT is a sequencing
 * refinement the stepper applies on top of the repair branch (a
 * temporal guard, not a branch-table row — documented there).
 * For v: only CNV_VALIDITY_RIGHTNESS removes the repair branch;
 * every other value (the named TRUTH/SINCERITY and any unnamed
 * claim — the open vocabulary) offers it, mirroring the kernel's
 * permissive reading. */
bool cnv_session_offered(cnv_sconfig config, cnv_ground g,
                         cnv_validity v, cnv_party offerer,
                         cnv_smove move, cnv_party party);

/* Session-state introspection (the cross-validation surface). */
cnv_ground   cnv_session_ground(cnv_session* s, int topic);
cnv_party    cnv_session_offerer(cnv_session* s, int topic);
cnv_validity cnv_session_claim(cnv_session* s, int topic);
bool         cnv_session_slot_open(cnv_session* s, int topic);
cnv_party    cnv_session_slot_party(cnv_session* s, int topic);

/* ============================================================
 * The runner — drive the kernel with a script (the value layer)
 * ============================================================ */

/* Execute `script` on the kernel `c`. Returns the number of steps
 * executed (n on success; else the index of the first step the
 * kernel rejected or that mislabeled its outcome) and sets *err to
 * the mirrored reason: a type-layer code where the kernel's reject
 * is structural, CNV_SES_ERR_GROUNDS where the kernel rejected a
 * structurally legal repair on grounds (the boundary class), or
 * CNV_SES_ERR_LABEL where the step's AGREE/CONTEST label disagreed
 * with the uptake arithmetic (the kernel still advanced — the run
 * stops there because the script's flow claim was wrong). The
 * runner never reads the checker: the two implementations meet
 * only in the battery's asserts. */
int cnv_session_run(cnv* c, const cnv_sstep* script,
                    int n, cnv_serr* err);

#ifdef __cplusplus
}
#endif

#endif /* PLANEX_CNV_SESSION_H */
