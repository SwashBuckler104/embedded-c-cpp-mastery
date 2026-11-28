#include "api.h"
#include "emb_test.h"

static uint32_t freq(uint32_t f_clk, const pwm_cfg_t *c) {
    return f_clk / ((c->psc + 1u) * (c->arr + 1u));
}

TEST(frequency_is_exact) {
    pwm_cfg_t c;
    REQUIRE(pwm_configure(84000000u, 1000u, 1000000u, 50, &c));
    CHECK_EQ(c.psc, 83);
    CHECK_EQ(c.arr, 999);
    CHECK_EQ(freq(84000000u, &c), 1000);
    REQUIRE(pwm_configure(72000000u, 20000u, 72000000u, 50, &c));
    CHECK_EQ(freq(72000000u, &c), 20000);
}

TEST(duty_endpoints) {
    pwm_cfg_t c;
    REQUIRE(pwm_configure(84000000u, 1000u, 1000000u, 100, &c));
    CHECK_EQ(c.ccr, c.arr + 1u); /* never goes low */
    REQUIRE(pwm_configure(84000000u, 1000u, 1000000u, 0, &c));
    CHECK_EQ(c.ccr, 0);
    REQUIRE(pwm_configure(84000000u, 1000u, 1000000u, 25, &c));
    CHECK_EQ(c.ccr, 250);
}

TEST(invalid_requests) {
    pwm_cfg_t c;
    CHECK(!pwm_configure(84000000u, 0u, 1000000u, 50, &c));
    CHECK(!pwm_configure(84000000u, 1000u, 1000000u, 101, &c));
    CHECK(!pwm_configure(84000000u, 3u, 1000000u, 50, &c)); /* 1e6 / 3 isn't whole */
    CHECK(!pwm_configure(84000000u, 10u, 1000000u, 50, &c)); /* 100000 counts > 65536 */
}
