/*
 * include/planex/px_test_seed.h — the PX_TEST_SEED protocol
 * (ADR-0061 Phase 1: one seed entry point for the ROOT test suites).
 *
 * Rules (registered in docs/reference/testing.md):
 *   1. FROZEN sites stay frozen: slice/, v5/, and the E2 engineering
 *      leg carry seeds that are part of published recomputable
 *      measurement contracts (the differential master gate). They do
 *      NOT read this protocol — changing them is a measurement-
 *      protocol change requiring its own ADR.
 *   2. ROOT suites call px_test_seed() once at startup. Unset
 *      environment -> the historical hardcoded default (bit-identical
 *      behavior when nothing overrides). Set -> the override value,
 *      for exploratory runs.
 *   3. A failing run prints the seed it used (px_test_seed_print),
 *      so the failure replays with PX_TEST_SEED=<printed>.
 *
 * Header-only, test-side only: nothing in src/ includes this file.
 * The tree has ZERO libc rand()/srand() calls — every randomized
 * suite uses its own xorshift64 state; this header makes the ROOT
 * ones overridable without touching the frozen ones.
 */
#ifndef PX_TEST_SEED_H
#define PX_TEST_SEED_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* One call per suite run: returns the seed this run should use. */
static inline uint64_t px_test_seed(const char *suite_name,
                                    uint64_t default_seed)
{
    const char *env = getenv("PX_TEST_SEED");
    if (env == NULL || env[0] == '\0') {
        return default_seed;
    }
    /* strtoull base 0: accepts decimal and 0x-prefixed hex */
    return strtoull(env, NULL, 0) ^ (suite_name ? 0 : 0);
}

/* Print the seed the suite actually used — call on FAILURE paths so
 * the run is replayable. Keep it a single stderr line, greppable. */
static inline void px_test_seed_print(const char *suite_name,
                                      uint64_t seed_used)
{
    fprintf(stderr, "[seed] %s: PX_TEST_SEED=0x%016llx "
                    "(export this to replay)\n",
            suite_name, (unsigned long long)seed_used);
}

#endif /* PX_TEST_SEED_H */
