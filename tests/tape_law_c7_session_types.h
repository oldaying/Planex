/* tape_law_c7_session_types.h — construction law C7: session types, full form (the C face of tape_st.py):
 * branch + recursion + duality — compiled to sentinels + a backjump table,
 * branch-aware stepping; the tape's gap-ification path is untouched.
 *
 * Assertion groups (pre-registered, one-to-one with the parent tape_st.py self-checks):
 *   ST1 expanded shape: the drag_choice protocol compiles to linear steps + choice x n + end x m
 *      (sentinels countable in the band).
 *   ST2 legal walk: sample x2 -> commit all green; straight to cancel all green
 *      (the branch's other arm).
 *   ST3 transgression rejected: menu.export is on no drag branch -> Gap.
 *   ST4 recursion loop: sample x5 -> cancel (multiple tail-recursion backjumps) all green.
 *   ST5 dual side: the responder running the dual protocol walks the same script all green.
 *   ST6 menu protocol (pure branching, no recursion): the menu.print branch all green;
 *      export before the opening rejected.
 *   ST7 branch-end backjump: after walking the print branch, choosing export (<end> -> choice).
 *   ST8 Tape integration: a branching protocol wired into px_tape_tape — a legal walk enters with 0 gaps,
 *      a transgressing kind is gap-ified (the one-sided promise law stands).
 *   ST9 dual involution: dual(dual(p)) expands to the same shape as p (educational:
 *      the compiled step sequences match item by item).
 */
#ifndef TAPE_C7_H
#define TAPE_C7_H

static int st_all_ok(const PXTapeOutcome *o, int n)
{
    for (int i = 0; i < n; i++) if (!o[i].ok) return 0;
    return n > 0;
}

/* script steps (guard, kind) */
typedef struct { const char *g, *k; } Stk;

static int st_run(PXTapeProtocol *sp, const Stk *script, int n,
                  PXTapeOutcome *outs)
{
    for (int i = 0; i < n; i++)
        outs[i] = px_tape_session_step_ext(sp, strcmp(script[i].g, "H") == 0,
                                      script[i].k);
    return 0;
}

static void test_construct_session_types(void)
{
    printf("Construction law C7: session types, full form (branch + recursion + duality)\n");

    /* ---- drag_choice: press, ack, [sample*, ack*]*, (commit|cancel),
     *      ack — mu recursion + nested choice (same shape as the parent) ---- */
    PXTapeProto *pdrag = px_tape_proto_send("gesture.press",
        px_tape_proto_recv("gesture.ack",
            px_tape_proto_rec("L",
                px_tape_proto_choose(
                    px_tape_proto_send("gesture.sample",
                        px_tape_proto_recv("gesture.ack", px_tape_proto_var("L"))),
                    px_tape_proto_choose(
                        px_tape_proto_send("gesture.commit",
                            px_tape_proto_recv("gesture.ack", px_tape_proto_nil())),
                        px_tape_proto_send("gesture.cancel",
                            px_tape_proto_recv("gesture.ack", px_tape_proto_nil())))))));

    PXTapeProtocol *sp = px_tape_proto_compile(pdrag);
    int nchoice = 0, nend = 0;
    for (int i = 0; i < sp->nsteps; i++) {
        const char *k = sp->steps[i].kind;
        if ((unsigned char)k[0] == 0xC2) {
            if (strcmp(k, "\u00abchoice\u00bb") == 0) nchoice++;
            if (strcmp(k, "\u00abend\u00bb") == 0) nend++;
        }
    }
    CHECK("ST1 drag_choice compiles to linear steps + branch sentinels + end sentinels",
          sp->nsteps > 8 && nchoice == 2 && nend >= 1);

    /* ---- ST2 legal walk: sample x2 -> commit ---- */
    Stk s1[] = {
        {"H", "gesture.press"}, {"M", "gesture.ack"},
        {"H", "gesture.sample"}, {"M", "gesture.ack"},
        {"H", "gesture.sample"}, {"M", "gesture.ack"},
        {"H", "gesture.commit"}, {"M", "gesture.ack"},
    };
    PXTapeProtocol *sp1 = px_tape_proto_compile(pdrag);
    PXTapeOutcome o1[8];
    st_run(sp1, s1, 8, o1);
    CHECK("ST2 legal walk sample x2 -> commit all green", st_all_ok(o1, 8));
    px_tape_protocol_free(sp1);

    /* ---- ST2b straight to cancel (the branch's other arm) ---- */
    Stk s2[] = {
        {"H", "gesture.press"}, {"M", "gesture.ack"},
        {"H", "gesture.cancel"}, {"M", "gesture.ack"},
    };
    PXTapeProtocol *sp2 = px_tape_proto_compile(pdrag);
    PXTapeOutcome o2[4];
    st_run(sp2, s2, 4, o2);
    CHECK("ST2b straight to cancel all green (the other arm)", st_all_ok(o2, 4));
    px_tape_protocol_free(sp2);

    /* ---- ST3 transgression rejected ---- */
    Stk s3[] = {
        {"H", "gesture.press"}, {"M", "gesture.ack"},
        {"H", "menu.export"},
    };
    PXTapeProtocol *sp3 = px_tape_proto_compile(pdrag);
    PXTapeOutcome o3[3];
    st_run(sp3, s3, 3, o3);
    CHECK("ST3 transgressing menu.export rejected (Gap explicit)",
          o3[0].ok && o3[1].ok && !o3[2].ok);
    px_tape_protocol_free(sp3);

    /* ---- ST4 recursion loop: sample x5 -> cancel ---- */
    Stk s4[14];
    s4[0] = (Stk){"H", "gesture.press"}; s4[1] = (Stk){"M", "gesture.ack"};
    for (int r = 0; r < 5; r++) {
        s4[2 + 2*r]     = (Stk){"H", "gesture.sample"};
        s4[2 + 2*r + 1]  = (Stk){"M", "gesture.ack"};
    }
    s4[12] = (Stk){"H", "gesture.cancel"}; s4[13] = (Stk){"M", "gesture.ack"};
    PXTapeProtocol *sp4 = px_tape_proto_compile(pdrag);
    PXTapeOutcome o4[14];
    st_run(sp4, s4, 14, o4);
    CHECK("ST4 recursion loop sample x5 -> cancel all green (multi-hop tail recursion)",
          st_all_ok(o4, 14));
    px_tape_protocol_free(sp4);

    /* ---- ST5 dual side: the responder runs the dual protocol over the same script ---- */
    PXTapeProto *pdual = px_tape_proto_dual(pdrag);
    PXTapeProtocol *sp5 = px_tape_proto_compile(pdual);
    /* the dual protocol swaps guards: the responder side interprets the actor flipped */
    PXTapeOutcome o5[8];
    for (int i = 0; i < 8; i++)
        o5[i] = px_tape_session_step_ext(sp5, strcmp(s1[i].g, "H") != 0,
                                    s1[i].k);
    CHECK("ST5 dual side (responder runs the dual protocol through script 1) all green",
          st_all_ok(o5, 8));
    px_tape_protocol_free(sp5);

    /* ---- ST9 dual involution: dual(dual(p)) compiles to the same step sequence ---- */
    PXTapeProto *pdd = px_tape_proto_dual(pdual);
    PXTapeProtocol *spdd = px_tape_proto_compile(pdd);
    int same = spdd->nsteps == sp->nsteps;
    if (same)
        for (int i = 0; i < sp->nsteps; i++)
            if (sp->steps[i].guard != spdd->steps[i].guard
                || strcmp(sp->steps[i].kind, spdd->steps[i].kind) != 0)
                { same = 0; break; }
    CHECK("ST9 dual involution: dual of dual = id (compiled steps equal item by item)", same);
    px_tape_proto_free(pdd);
    px_tape_protocol_free(spdd);

    /* ---- ST6 menu protocol (pure branching, no recursion) ---- */
    PXTapeProto *pmenu = px_tape_proto_send("menu.open",
        px_tape_proto_recv("menu.ack",
            px_tape_proto_choose(
                px_tape_proto_send("menu.export",
                    px_tape_proto_recv("menu.done", px_tape_proto_nil())),
                px_tape_proto_send("menu.print",
                    px_tape_proto_recv("menu.done", px_tape_proto_nil())))));
    Stk sm[] = {
        {"H", "menu.open"}, {"M", "menu.ack"},
        {"H", "menu.print"}, {"M", "menu.done"},
    };
    PXTapeProtocol *spm = px_tape_proto_compile(pmenu);
    PXTapeOutcome om[4];
    st_run(spm, sm, 4, om);
    CHECK("ST6 menu protocol menu.print branch all green", st_all_ok(om, 4));

    /* bad script: export before the opening (a fresh compiled instance — after walking
     * the print branch the spm cursor sits at the branch end, and under the <end> backjump
     * semantics export is a legal re-pick; the before-the-opening meaning must be judged from i=0 — same shape as the parent: a fresh protocol instance runs the script) */
    Stk sbad[] = { {"H", "menu.export"} };
    PXTapeProtocol *spm2 = px_tape_proto_compile(pmenu);
    PXTapeOutcome obad[1];
    st_run(spm2, sbad, 1, obad);
    CHECK("ST6b bad script: menu.export before the opening is rejected", !obad[0].ok);
    px_tape_protocol_free(spm2);

    /* ---- ST7 branch-end backjump: walk the print branch, then pick export ---- */
    Stk sre[] = {
        {"H", "menu.open"}, {"M", "menu.ack"},
        {"H", "menu.print"}, {"M", "menu.done"},
        {"H", "menu.export"}, {"M", "menu.done"},
    };
    PXTapeProtocol *spre = px_tape_proto_compile(pmenu);
    PXTapeOutcome ore[6];
    st_run(spre, sre, 6, ore);
    CHECK("ST7 branch-end backjump (<end> -> choice re-picks the other arm)",
          st_all_ok(ore, 6));
    px_tape_protocol_free(spre);
    px_tape_protocol_free(spm);
    px_tape_proto_free(pmenu);

    /* ---- ST8 Tape integration: a branching protocol wired into px_tape_tape ---- */
    PXTapeProtocol *spt = px_tape_proto_compile(pdrag);
    PXTape t;
    px_tape_init(&t, "st", spt);
    const char *kinds[] = { "gesture.press", "gesture.ack",
                            "gesture.sample", "gesture.ack",
                            "gesture.cancel", "gesture.ack" };
    const bool humans[] = { true, false, true, false, true, false };
    size_t gaps = 0, appended = 0;
    for (int i = 0; i < 6; i++) {
        const char *gr = px_tape_append(&t, kinds[i], "{}", NULL, 0,
            humans[i] ? PX_TAPE_ACTOR_HUMAN : PX_TAPE_ACTOR_MACHINE);
        if (gr) gaps++;
        else appended++;
    }
    CHECK("ST8 legal walk enters 6 entries, 0 gaps (gap-ification path untouched)",
          appended == 6 && gaps == 0);
    const char *gr = px_tape_append(&t, "menu.export", "{}", NULL, 0,
                                    PX_TAPE_ACTOR_HUMAN);
    CHECK("ST8b transgressing menu.export gap-ified (no popup, not swallowed — one-sided promise law)",
          gr != NULL);
    px_tape_free(&t);
    px_tape_protocol_free(spt);   /* found by ASan's first run (ADR-0061 P2a):
                              * ST8's compiled product spt was never freed —
                              * the sole source of the 717B/36-object leak. */

    px_tape_protocol_free(sp);
    px_tape_proto_free(pdual);
    px_tape_proto_free(pdrag);
}

#endif /* TAPE_C7_H */
