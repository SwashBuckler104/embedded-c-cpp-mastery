/*
 * padding_probe.c - natural alignment and the padding it forces.
 * Rule (for the usual ABIs: x86-64 SysV, AAPCS on ARM):
 *   - each member starts at an offset that is a multiple of its alignment
 *   - the struct's alignment is the largest member alignment
 *   - the struct's size is rounded up to a multiple of its alignment, so
 *     that every element of an array of it is aligned too
 */
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "emb_test.h"

typedef struct {   /* offset */
    uint8_t a;     /* 0          then 3 bytes padding */
    uint32_t b;    /* 4 */
    uint8_t c;     /* 8          then 1 byte padding  */
    uint16_t d;    /* 10 */
} bad_order_t;     /* size 12, align 4: 4 of 12 bytes are padding */

typedef struct {
    uint32_t b;    /* 0 */
    uint16_t d;    /* 4 */
    uint8_t a;     /* 6 */
    uint8_t c;     /* 7 */
} good_order_t;    /* size 8, same data */

typedef struct {
    uint64_t t;    /* 0  (align 8) */
    uint8_t flag;  /* 8  then 7 bytes tail padding so arrays stay aligned */
} tail_padded_t;   /* size 16 */

_Static_assert(sizeof(bad_order_t) == 12, "bad_order_t layout");
_Static_assert(sizeof(good_order_t) == 8, "good_order_t layout");
_Static_assert(offsetof(bad_order_t, b) == 4, "3 bytes of padding after a");
_Static_assert(alignof(tail_padded_t) == 8, "struct alignment = max member alignment");

TEST(layout_numbers) {
    printf("bad_order_t   size %zu align %zu\n", sizeof(bad_order_t), alignof(bad_order_t));
    printf("good_order_t  size %zu align %zu\n", sizeof(good_order_t), alignof(good_order_t));
    printf("tail_padded_t size %zu align %zu\n", sizeof(tail_padded_t), alignof(tail_padded_t));
    CHECK_EQ(offsetof(bad_order_t, d), 10);
    CHECK_EQ(offsetof(good_order_t, c), 7);
    CHECK_EQ(sizeof(tail_padded_t), 16);
    /* An array of 100 bad_order_t wastes 400 bytes of RAM compared to good_order_t. */
    CHECK_EQ(100 * (sizeof(bad_order_t) - sizeof(good_order_t)), 400);
}

/* Over-alignment: DMA engines and caches often need 32/64-byte alignment. */
static _Alignas(32) uint8_t s_dma_buffer[256];

TEST(explicit_alignment) {
    CHECK_EQ((uintptr_t)s_dma_buffer % 32u, 0u);
    _Alignas(64) uint8_t line[64];
    CHECK_EQ((uintptr_t)line % 64u, 0u);
    (void)line;
}
