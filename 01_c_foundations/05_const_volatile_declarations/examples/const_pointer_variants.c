/*
 * const_pointer_variants.c - where `const` sits decides WHAT is read-only.
 * Read declarations right to left, starting at the name:
 *
 *   const uint32_t *p        p is a pointer to a const uint32_t   (data locked)
 *   uint32_t const *p        same thing; `const` binds to its left, or right if nothing is left
 *   uint32_t *const p        p is a const pointer to uint32_t     (pointer locked)
 *   const uint32_t *const p  both locked
 *
 * The lines marked "does not compile" are left commented out; uncomment any of
 * them to see the diagnostic.
 */
#include <stdint.h>

#include "emb_test.h"

/* A const parameter is a promise to the caller: this function only reads. */
static uint32_t checksum(const uint8_t *data, uint32_t len) {
    uint32_t sum = 0;
    for (uint32_t i = 0; i < len; i++) {
        sum += data[i];
        /* data[i] = 0;   does not compile: assignment of read-only location */
    }
    return sum;
}

TEST(pointer_to_const) {
    uint32_t a = 1;
    uint32_t b = 2;
    const uint32_t *p = &a;
    /* *p = 5;          does not compile: the pointee is read-only through p */
    p = &b;             /* fine: p itself can move */
    a = 10;             /* fine: `a` is not const, only the view through p is */
    CHECK_EQ(*p, 2);
}

TEST(const_pointer) {
    uint32_t a = 1;
    uint32_t b = 2;
    uint32_t *const p = &a;
    *p = 5;             /* fine: data is writable */
    /* p = &b;          does not compile: p is read-only */
    (void)b;
    CHECK_EQ(a, 5);
}

TEST(const_pointer_to_const) {
    static const uint8_t kFirmwareId[4] = {'E', 'C', 'C', '1'};
    const uint8_t *const id = kFirmwareId; /* typical for a ROM table pointer */
    CHECK_EQ(checksum(id, 4), (uint32_t)('E' + 'C' + 'C' + '1'));
}

TEST(const_correctness_flows_one_way) {
    uint8_t buf[3] = {1, 2, 3};
    /* Adding const is implicit and safe (a writable buffer can be read). */
    CHECK_EQ(checksum(buf, 3), 6);
    /* Removing const needs a cast, and writing through the result is UB if the
     * object was defined const (it may live in flash or read-only pages). */
}
