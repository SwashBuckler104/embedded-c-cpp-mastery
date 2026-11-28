#include <stdint.h>

#include "emb_test.h"
#include "ring_gen.h"

typedef struct {
    int16_t ax, ay, az;
    uint32_t t_us;
} imu_sample_t;

DEFINE_RING(byte_ring, uint8_t, 8)
DEFINE_RING(imu_ring, imu_sample_t, 4)

/* Compile-time check: DEFINE_RING(bad_ring, int, 6) must fail to compile.
 * Uncomment to see the error message:
 * DEFINE_RING(bad_ring, int, 6)
 */

TEST(fifo_order_and_full_empty) {
    byte_ring_t r;
    byte_ring_init(&r);
    uint8_t v = 0;
    CHECK(!byte_ring_pop(&r, &v));
    for (uint8_t i = 0; i < 8; i++) {
        CHECK(byte_ring_push(&r, (uint8_t)(i * 10u)));
    }
    CHECK(!byte_ring_push(&r, 99)); /* all 8 slots usable, then full */
    CHECK_EQ(byte_ring_count(&r), 8);
    for (uint8_t i = 0; i < 8; i++) {
        CHECK(byte_ring_pop(&r, &v));
        CHECK_EQ(v, i * 10u);
    }
    CHECK(!byte_ring_pop(&r, &v));
    CHECK_EQ(byte_ring_count(&r), 0);
}

TEST(struct_elements) {
    imu_ring_t r;
    imu_ring_init(&r);
    CHECK(imu_ring_push(&r, (imu_sample_t){1, 2, 1000, 100}));
    CHECK(imu_ring_push(&r, (imu_sample_t){3, 4, 1001, 200}));
    imu_sample_t s = {0, 0, 0, 0};
    CHECK(imu_ring_pop(&r, &s));
    CHECK_EQ(s.az, 1000);
    CHECK_EQ(s.t_us, 100);
    CHECK_EQ(imu_ring_count(&r), 1);
}

TEST(index_wraparound) {
    byte_ring_t r;
    byte_ring_init(&r);
    r.head = r.tail = UINT32_MAX - 2; /* simulate a long uptime */
    uint8_t v = 0;
    for (uint8_t i = 0; i < 6; i++) {
        CHECK(byte_ring_push(&r, i));
    }
    CHECK_EQ(byte_ring_count(&r), 6);
    for (uint8_t i = 0; i < 6; i++) {
        CHECK(byte_ring_pop(&r, &v));
        CHECK_EQ(v, i);
    }
    CHECK_EQ(byte_ring_count(&r), 0);
}

TEST(interleaved_push_pop) {
    byte_ring_t r;
    byte_ring_init(&r);
    uint8_t v = 0;
    uint8_t next_in = 0, next_out = 0;
    for (int round = 0; round < 100; round++) {
        for (int k = 0; k < 3; k++) {
            CHECK(byte_ring_push(&r, next_in++));
        }
        for (int k = 0; k < 3; k++) {
            CHECK(byte_ring_pop(&r, &v));
            CHECK_EQ(v, next_out++);
        }
    }
}
