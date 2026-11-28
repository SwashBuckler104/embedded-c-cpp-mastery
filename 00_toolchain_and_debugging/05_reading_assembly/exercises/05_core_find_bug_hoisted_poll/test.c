#include <stdio.h>

#include "api.h"
#include "emb_test.h"

TEST(sees_the_interrupt) {
    uint64_t spins = 0;
    /* Enough spins for many seconds: the timer fires after 5 ms. */
    CHECK(wait_for_timer(UINT64_C(50000000000), &spins));
    printf("flag seen after %llu spins\n", (unsigned long long)spins);
    CHECK(spins > 0);
}

TEST(times_out_when_the_budget_is_tiny) {
    uint64_t spins = 0;
    CHECK(!wait_for_timer(10, &spins));
    CHECK_EQ(spins, 10);
}
