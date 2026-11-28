#include <stdint.h>

#include "api.h"
#include "emb_test.h"

static double freq(uint32_t f_clk, uint32_t psc, uint32_t arr) {
    return (double)f_clk / ((double)(psc + 1u) * (double)(arr + 1u));
}

TEST(exact_divisions) {
    uint32_t psc = 0, arr = 0;
    REQUIRE(timer_config(84000000u, 1000u, &psc, &arr)); /* N = 84000 */
    CHECK_EQ(psc, 1);    /* P = 2: smallest with 84000 / P <= 65536 */
    CHECK_EQ(arr, 41999);
    REQUIRE(timer_config(72000000u, 20000u, &psc, &arr)); /* 20 kHz motor PWM, N = 3600 */
    CHECK_EQ(psc, 0);
    CHECK_EQ(arr, 3599);
    REQUIRE(timer_config(1000000u, 1000000u, &psc, &arr));
    CHECK_EQ(psc, 0);
    CHECK_EQ(arr, 0);
}

TEST(slow_and_inexact) {
    uint32_t psc = 0, arr = 0;
    REQUIRE(timer_config(84000000u, 1u, &psc, &arr)); /* 1 Hz: N = 84e6 */
    CHECK_EQ(psc, 1281);                             /* ceil(84e6 / 65536) - 1 */
    CHECK(arr <= 65535u);
    double f = freq(84000000u, psc, arr);
    CHECK(f > 0.9999 && f < 1.0001);
    REQUIRE(timer_config(16000000u, 7u, &psc, &arr));
    f = freq(16000000u, psc, arr);
    CHECK(f > 6.999 && f < 7.001);
}

TEST(impossible_requests) {
    uint32_t psc = 7, arr = 7;
    CHECK(!timer_config(16000000u, 0u, &psc, &arr));
    CHECK(!timer_config(16000000u, 32000000u, &psc, &arr));
    CHECK(!timer_config(4294967295u, 0u, &psc, &arr));
}

TEST(duty_cycles) {
    CHECK_EQ(pwm_ccr(999, 0), 0);
    CHECK_EQ(pwm_ccr(999, 250), 250);
    CHECK_EQ(pwm_ccr(999, 1000), 1000); /* ARR + 1: always active */
    CHECK_EQ(pwm_ccr(41999, 500), 21000);
    CHECK_EQ(pwm_ccr(2, 500), 2); /* 1.5 counts rounds to 2 */
}
