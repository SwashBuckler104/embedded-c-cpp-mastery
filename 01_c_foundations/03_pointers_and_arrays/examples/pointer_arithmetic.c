/*
 * pointer_arithmetic.c - p + n moves n *elements*, i.e. n * sizeof(*p) bytes.
 * Subtracting two pointers into the same array gives an element count
 * (type ptrdiff_t). Pointers may point one past the last element, but that
 * position must never be dereferenced.
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

typedef struct {
    uint32_t timestamp_ms;
    int16_t accel[3];
    uint16_t status;
} imu_sample_t; /* 4 + 6 + 2 = 12 bytes, no padding */

TEST(arithmetic_scales_by_element_size) {
    uint8_t bytes[8];
    uint32_t words[8];
    imu_sample_t samples[8];

    CHECK_EQ((uintptr_t)(bytes + 3) - (uintptr_t)bytes, 3);
    CHECK_EQ((uintptr_t)(words + 3) - (uintptr_t)words, 12);
    CHECK_EQ((uintptr_t)(samples + 3) - (uintptr_t)samples, 3 * sizeof(imu_sample_t));
    CHECK_EQ(sizeof(imu_sample_t), 12);
}

TEST(subscript_is_pointer_arithmetic) {
    int32_t a[4] = {10, 20, 30, 40};
    /* a[i] is defined as *(a + i). Addition commutes, so i[a] also works
     * (never write that in real code). */
    CHECK_EQ(a[2], *(a + 2));
    CHECK_EQ(2 [a], 30);
    CHECK_EQ(*a, 10);
}

TEST(pointer_difference_is_element_count) {
    const char msg[] = "$GPGGA,123519";
    const char *comma = msg;
    while (*comma != ',' && *comma != '\0') {
        comma++;
    }
    const ptrdiff_t prefix_len = comma - msg; /* elements, not bytes */
    CHECK_EQ(prefix_len, 6);
}

TEST(one_past_the_end_loop) {
    /* The idiomatic half-open range [begin, end): end may be formed and
     * compared, never dereferenced. */
    const int16_t samples[] = {-3, 7, 2, -8, 5};
    const int16_t *const end = samples + sizeof samples / sizeof samples[0];
    int32_t sum = 0;
    for (const int16_t *p = samples; p != end; p++) {
        sum += *p;
    }
    CHECK_EQ(sum, 3);
}

TEST(walking_a_byte_buffer) {
    /* A typical parser: one cursor that advances through a received frame. */
    const uint8_t frame[] = {0xAA, 0x03, 0x10, 0x20, 0x30, 0x60};
    const uint8_t *cur = frame;
    CHECK_EQ(*cur++, 0xAA);          /* sync byte */
    const uint8_t len = *cur++;      /* payload length */
    uint8_t sum = 0;
    for (const uint8_t *stop = cur + len; cur != stop; cur++) {
        sum = (uint8_t)(sum + *cur);
    }
    CHECK_EQ(sum, 0x60);
    CHECK_EQ(*cur, 0x60);            /* checksum byte follows the payload */
    printf("parsed %u payload bytes, checksum 0x%02X\n", (unsigned)len, (unsigned)sum);
}
