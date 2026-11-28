#include "api.h"
#include "emb_test.h"

TEST(fill_drain_all_slots) {
    ringbuf_t r;
    rb_init(&r);
    uint8_t v = 0;
    CHECK(!rb_pop(&r, &v));
    for (unsigned i = 0; i < RB_CAP; i++) {
        CHECK(rb_push(&r, (uint8_t)i));
    }
    CHECK(!rb_push(&r, 99)); /* all 16 slots usable, then full */
    CHECK_EQ(rb_count(&r), RB_CAP);
    CHECK(rb_peek(&r, &v) && v == 0);
    for (unsigned i = 0; i < RB_CAP; i++) {
        CHECK(rb_pop(&r, &v) && v == (uint8_t)i);
    }
    CHECK_EQ(rb_count(&r), 0);
}

TEST(index_overflow_is_harmless) {
    ringbuf_t r;
    rb_init(&r);
    r.head = r.tail = 0xFFFFFFF8u;
    for (unsigned round = 0; round < 3; round++) {
        for (unsigned i = 0; i < 10; i++) {
            CHECK(rb_push(&r, (uint8_t)(i + round)));
        }
        CHECK_EQ(rb_count(&r), 10);
        uint8_t v;
        for (unsigned i = 0; i < 10; i++) {
            CHECK(rb_pop(&r, &v) && v == (uint8_t)(i + round));
        }
    }
}
