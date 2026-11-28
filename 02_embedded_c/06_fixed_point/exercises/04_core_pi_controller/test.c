#include "api.h"
#include "emb_test.h"

TEST(proportional_and_integral_parts) {
    pi_q16_t c;
    pi_init(&c, Q16(0.5), Q16(0.1), Q16(-1.0), Q16(1.0));
    /* error 0.4: P = 0.2, I accumulates 0.04 per step */
    int32_t out = pi_step(&c, Q16(1.0), Q16(0.6));
    CHECK(out >= Q16(0.24) - 2 && out <= Q16(0.24) + 2);
    out = pi_step(&c, Q16(1.0), Q16(0.6));
    CHECK(out >= Q16(0.28) - 2 && out <= Q16(0.28) + 2);
    CHECK(c.integ >= Q16(0.08) - 2 && c.integ <= Q16(0.08) + 2);
}

TEST(output_saturates) {
    pi_q16_t c;
    pi_init(&c, Q16(10.0), 0, Q16(-1.0), Q16(1.0));
    CHECK_EQ(pi_step(&c, Q16(5.0), 0), Q16(1.0));
    CHECK_EQ(pi_step(&c, -Q16(5.0), 0), Q16(-1.0));
}

TEST(no_integrator_windup) {
    pi_q16_t c;
    pi_init(&c, Q16(0.2), Q16(0.05), Q16(-1.0), Q16(1.0));
    /* Motor stalled: a large error for a long time. */
    for (int i = 0; i < 1000; i++) {
        pi_step(&c, Q16(10.0), 0);
    }
    CHECK_EQ(c.integ, Q16(1.0)); /* clamped, not 500 */
    /* The load frees up and the measurement overshoots: the output must come
     * off the limit immediately, not after unwinding hundreds of steps. */
    int32_t out = pi_step(&c, Q16(10.0), Q16(12.0)); /* error -2: P = -0.4 */
    CHECK(out < Q16(0.7));
}

TEST(huge_errors_dont_overflow) {
    pi_q16_t c;
    pi_init(&c, Q16(1.0), Q16(1.0), Q16(-100.0), Q16(100.0));
    CHECK_EQ(pi_step(&c, INT32_MAX, INT32_MIN), Q16(100.0)); /* difference doesn't fit in 32 bits */
    CHECK_EQ(pi_step(&c, INT32_MIN, INT32_MAX), Q16(-100.0));
    pi_reset(&c);
    CHECK_EQ(c.integ, 0);
}
