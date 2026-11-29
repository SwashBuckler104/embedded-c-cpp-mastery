#include <stddef.h>
#include <stdint.h>

#include "api.h"
#include "emb_test.h"

static void count(void *ctx) { (*(unsigned *)ctx)++; }

static swtimer_t *s_self;
static unsigned s_self_fired;
static void one_shot(void *ctx) {
    (void)ctx;
    s_self_fired++;
    swtimer_destroy(s_self);
}

static void destroy_all(swtimer_t **t, size_t n) {
    for (size_t i = 0; i < n; i++) {
        swtimer_destroy(t[i]);
    }
}

TEST(periodic_firing_with_carry) {
    unsigned a = 0, b = 0;
    swtimer_t *t[2] = {swtimer_create(10, count, &a), swtimer_create(25, count, &b)};
    REQUIRE(t[0] != NULL && t[1] != NULL);
    CHECK(t[0] != t[1]);
    CHECK_EQ(swtimer_live_count(), 2u);
    for (int i = 0; i < 20; i++) {
        swtimer_advance(5); /* 100 ms in 5 ms steps */
    }
    CHECK_EQ(a, 10u);
    CHECK_EQ(b, 4u);
    swtimer_advance(25); /* one big step: 10 ms timer fires twice, 25 ms timer once */
    CHECK_EQ(a, 12u);
    CHECK_EQ(b, 5u);
    swtimer_advance(5); /* 5 ms carried over + 5 = another 10 ms period */
    CHECK_EQ(a, 13u);
    destroy_all(t, 2);
    CHECK_EQ(swtimer_live_count(), 0u);
}

TEST(invalid_arguments_and_pool_limit) {
    unsigned n = 0;
    CHECK(swtimer_create(0, count, &n) == NULL);
    CHECK(swtimer_create(10, NULL, &n) == NULL);
    swtimer_t *t[SWTIMER_POOL];
    for (size_t i = 0; i < SWTIMER_POOL; i++) {
        t[i] = swtimer_create(10, count, &n);
        REQUIRE(t[i] != NULL);
    }
    CHECK(swtimer_create(10, count, &n) == NULL);
    destroy_all(t, SWTIMER_POOL);
}

TEST(bad_handles_are_rejected) {
    unsigned n = 0;
    swtimer_t *t = swtimer_create(10, count, &n);
    REQUIRE(t != NULL);
    CHECK_EQ(swtimer_destroy(t), 0);
    CHECK_EQ(swtimer_destroy(t), -1); /* double destroy */
    CHECK_EQ(swtimer_destroy(NULL), -1);
    static uint64_t not_a_timer[8];
    CHECK_EQ(swtimer_destroy((swtimer_t *)(void *)not_a_timer), -1);
    CHECK_EQ(swtimer_live_count(), 0u);
}

TEST(callback_may_destroy_its_own_timer) {
    s_self_fired = 0;
    s_self = swtimer_create(10, one_shot, NULL);
    REQUIRE(s_self != NULL);
    swtimer_advance(50); /* would fire 5 times, but the first call destroys it */
    CHECK_EQ(s_self_fired, 1u);
    CHECK_EQ(swtimer_live_count(), 0u);
}
