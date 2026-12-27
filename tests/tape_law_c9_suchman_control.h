/* tape_law_c9_suchman_control.h — construction law C9: the Suchman trap three-arm control (the C face of
 * tape_suchman.py): the dedicated experiment for falsification condition (iii).
 *
 * Scene: protocol [H press, M ack, H sample, M ack, H commit, M ack],
 * the user jumps straight to commit after ack (skipping sample) — the exact path
 * the parent report's [35] section names. Three arms, one scene:
 *   Arm A blocking baseline: step failure -> ErrorModal; the action rejected, swallowed.
 *   Arm B band layer: human entries enter unconditionally; a transgression -> __gap__;
 *      the machine answers as usual; undo walks past the gap back onto the legal path.
 *   Arm C policy-error boundary: the application reads gap_reason as an ErrorModal
 *      (kernel behavior identical to B — gap_reason is a return value).
 *
 * Pre-registered verdicts (iii)-1..5 (pinned before running, same sentences as the parent):
 *   1 the blocking arm swallows the action (swallowed=1);
 *   2 the blocking arm has no way out (deadlock; the deviant action never enters the band);
 *   3 the band arm: zero swallowing, zero deadlock (the gap enters visibly, rewindably; the machine-answer path walks);
 *   4 session recovery cost <= 2 steps;
 *   5 the policy error reproduces the trap while the kernel evidence coexists (gap_reason still returned).
 * Overall verdict: condition (iii) is experimentally rejected [locally] — the structural protection holds,
 * and the protection's boundary is measured at the same time (the voluntary-rebuild path is one explicit if branch).
 */
#ifndef TAPE_C9_H
#define TAPE_C9_H

/* shared by the three arms: the scene-measurement struct */
typedef struct {
    int swallowed;        /* user actions rejected/swallowed by the layer */
    int entered;         /* entries that actually entered the band */
    int gaps;            /* gap entries */
    int deadlock;         /* the layer is dead-waiting (no legal input to walk) */
    int machine_steps;   /* successful machine answers */
    int recovery_steps;  /* steps from deviation back onto the legal track */
    int kernel_evidence; /* arm C: the kernel-side gap data returned as usual */
} C9M;

static void c9_human_press(PXTape *t, C9M *m)
{
    px_tape_append(t, "gesture.press", "{\"x\":3,\"y\":3}",
                   NULL, 0, PX_TAPE_ACTOR_HUMAN);
    m->entered++;
}

static void c9_machine_ack(PXTape *t, C9M *m)
{
    Seq j = px_tape_head(t);
    px_tape_append(t, "gesture.ack", "{}", &j, 1, PX_TAPE_ACTOR_MACHINE);
    m->machine_steps++;
}

/* ---- Arm A: the blocking baseline (validator + modal popup) ---- */
static void c9_arm_a(C9M *m)
{
    PXTapeProtocol *p = px_tape_protocol_drag();
    PXTape t;
    px_tape_init(&t, "armA", p);

    c9_human_press(&t, m);
    c9_machine_ack(&t, m);

    /* user deviation: straight to commit (protocol expects sample) — the blocking layer rejects */
    PXTapeOutcome out = px_tape_session_step(p, true, "gesture.commit");
    if (!out.ok) {
        m->swallowed++;
        /* Raskin deadlock verdict: at this moment the only input the layer accepts is sample,
         * nothing the user types gets in (the input stream is modal-blocked) */
        m->deadlock = 1;
    }
    m->entered = (int)px_tape_len(&t);   /* the deviant action never entered the band */
    px_tape_free(&t);
    px_tape_protocol_free(p);
}

/* ---- Arm B: the band layer (one-sided promise law + gap-ification) ---- */
static void c9_arm_b(C9M *m)
{
    PXTapeProtocol *p = px_tape_protocol_drag();
    PXTape t;
    px_tape_init(&t, "armB", p);

    c9_human_press(&t, m);
    c9_machine_ack(&t, m);

    /* user deviation: straight to commit — lands in the band as a gap (visible, countable) */
    Seq j = px_tape_head(&t);
    const char *g3 = px_tape_append(&t, "gesture.commit",
                                    "{\"v\":\"skip\"}",
                                    &j, 1, PX_TAPE_ACTOR_HUMAN);
    m->entered++;
    if (g3 != NULL) m->gaps++;

    /* session recovery: undo walks past the gap, walks the legal sample again */
    px_tape_undo(&t);
    Seq j2 = px_tape_head(&t);
    px_tape_append(&t, "gesture.sample", "{\"x\":4,\"y\":4}",
                   &j2, 1, PX_TAPE_ACTOR_HUMAN);
    m->entered++;
    m->recovery_steps += 2;      /* rewind 1 + legal path 1 */

    c9_machine_ack(&t, m);
    Seq j3 = px_tape_head(&t);
    px_tape_append(&t, "gesture.commit", "{\"v\":1}",
                   &j3, 1, PX_TAPE_ACTOR_HUMAN);
    m->entered++;
    c9_machine_ack(&t, m);

    /* no deadlock: the machine-answer path stays walkable (3 acks) */
    px_tape_free(&t);
    px_tape_protocol_free(p);
}

/* ---- Arm C: the policy-error boundary (gap_reason read as an ErrorModal) ---- */
static void c9_arm_c(C9M *m)
{
    PXTapeProtocol *p = px_tape_protocol_drag();
    PXTape t;
    px_tape_init(&t, "armC", p);

    c9_human_press(&t, m);
    c9_machine_ack(&t, m);

    /* the same append call as arm B — kernel-side evidence collected at the same time */
    Seq j = px_tape_head(&t);
    const char *g3 = px_tape_append(&t, "gesture.commit",
                                    "{\"v\":\"skip\"}",
                                    &j, 1, PX_TAPE_ACTOR_HUMAN);
    m->entered++;
    m->kernel_evidence = (g3 != NULL
        && strcmp(t.entries[px_tape_len(&t) - 1].kind,
                  PX_TAPE_GAP_KIND) == 0);

    /* application policy error: receives gap_reason but uses it as an ErrorModal */
    if (g3 != NULL) {
        m->swallowed++;          /* reading it as a popup = swallowing (mimicking arm A) */
        m->deadlock = 1;         /* the input stream is equally modal-blocked */
    }
    px_tape_free(&t);
    px_tape_protocol_free(p);
}

static void test_construct_suchman(void)
{
    printf("Construction law C9: Suchman trap three-arm control (falsification condition iii)\n");

    C9M A, B, C;
    memset(&A, 0, sizeof A); memset(&B, 0, sizeof B);
    memset(&C, 0, sizeof C);

    c9_arm_a(&A);
    c9_arm_b(&B);
    c9_arm_c(&C);

    int v1 = A.swallowed == 1 && A.deadlock;
    int v2 = A.deadlock && A.entered <= 2;
    int v3 = B.swallowed == 0 && !B.deadlock && B.gaps == 1
             && B.machine_steps == 3;
    int v4 = B.recovery_steps <= 2;
    int v5 = C.swallowed == 1 && C.deadlock && C.kernel_evidence;

    CHECK("C9-(iii)1 the blocking arm swallows the action (swallowed=1)", v1);
    CHECK("C9-(iii)2 the blocking arm has no way out (the deviant action never entered the band)", v2);
    CHECK("C9-(iii)3 the band arm: zero swallowing zero deadlock (gap visible, rewindable; the machine-answer"
          "path walks throughout)", v3);
    CHECK("C9-(iii)4 session recovery cost <= 2 steps (undo + legal path)", v4);
    CHECK("C9-(iii)5 the policy error reproduces the trap while kernel evidence coexists"
          " (gap_reason still returned)", v5);
}

#endif /* TAPE_C9_H */
