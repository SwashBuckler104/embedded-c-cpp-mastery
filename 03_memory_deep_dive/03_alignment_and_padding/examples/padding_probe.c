/*
 * padding_probe.c - natural alignment and the padding it forces
 *
 * The rule on the usual ABIs (x86-64 System V, AAPCS on ARM):
 *   - each member starts at an offset that is a multiple of its alignment
 *   - the struct's alignment is the largest member alignment
 *   - the struct's size is rounded up to a multiple of its alignment, so
 *     every element of an array of it is aligned too
 *
 *   bad_order_t:   a . . . b b b b c . d d     12 bytes, 4 of them padding
 *   good_order_t:  b b b b d d a c              8 bytes, same data
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g padding_probe.c -o padding_probe && ./padding_probe
 */
#include <stdalign.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* offset:            0, then 3 bytes padding; 4; 8, then 1 byte padding; 10 */
typedef struct {
    uint8_t a;
    uint32_t b;
    uint8_t c;
    uint16_t d;
} bad_order_t;

/* Largest first: offsets 0, 4, 6, 7. No padding at all. */
typedef struct {
    uint32_t b;
    uint16_t d;
    uint8_t a;
    uint8_t c;
} good_order_t;

/* t at 0 (alignment 8), flag at 8, then 7 bytes of tail padding */
typedef struct {
    uint64_t t;
    uint8_t flag;
} tail_padded_t;

/* The compiler can check a layout for you at build time. */
_Static_assert(sizeof(good_order_t) == 8, "good_order_t has no padding");

/* Over-alignment: DMA engines and caches often need 32- or 64-byte alignment. */
static _Alignas(32) uint8_t s_dma_buffer[256];

int main(void) {
    printf("--- 1. Member order changes the size ---\n");
    printf("bad_order_t   size %2zu  align %zu\n", sizeof(bad_order_t), alignof(bad_order_t));
    printf("good_order_t  size %2zu  align %zu\n", sizeof(good_order_t), alignof(good_order_t));
    printf("offsetof(bad_order_t, b)  = %zu  (3 padding bytes after a)\n",
           offsetof(bad_order_t, b));
    printf("offsetof(bad_order_t, d)  = %zu  (1 padding byte after c)\n",
           offsetof(bad_order_t, d));
    printf("offsetof(good_order_t, c) = %zu\n", offsetof(good_order_t, c));
    printf("100 of each: %zu vs %zu bytes  (%zu bytes of RAM wasted on padding)\n",
           100 * sizeof(bad_order_t), 100 * sizeof(good_order_t),
           100 * (sizeof(bad_order_t) - sizeof(good_order_t)));

    printf("\n--- 2. Tail padding keeps arrays aligned ---\n");
    printf("tail_padded_t size %zu  align %zu  (9 bytes of data, rounded up to 16)\n",
           sizeof(tail_padded_t), alignof(tail_padded_t));
    tail_padded_t arr[2];
    printf("arr[1] is %td bytes after arr[0], so arr[1].t is 8-byte aligned too\n",
           (char *)&arr[1] - (char *)&arr[0]);

    printf("\n--- 3. _Alignas asks for more alignment ---\n");
    printf("s_dma_buffer address %% 32 = %u\n", (unsigned)((uintptr_t)s_dma_buffer % 32u));
    _Alignas(64) uint8_t line[64];
    line[0] = 0;
    printf("line address %% 64         = %u  (works for locals too)\n",
           (unsigned)((uintptr_t)line % 64u));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Member order changes the size ---
 *   bad_order_t   size 12  align 4
 *   good_order_t  size  8  align 4
 *   offsetof(bad_order_t, b)  = 4  (3 padding bytes after a)
 *   offsetof(bad_order_t, d)  = 10  (1 padding byte after c)
 *   offsetof(good_order_t, c) = 7
 *   100 of each: 1200 vs 800 bytes  (400 bytes of RAM wasted on padding)
 *
 *   --- 2. Tail padding keeps arrays aligned ---
 *   tail_padded_t size 16  align 8  (9 bytes of data, rounded up to 16)
 *   arr[1] is 16 bytes after arr[0], so arr[1].t is 8-byte aligned too
 *
 *   --- 3. _Alignas asks for more alignment ---
 *   s_dma_buffer address % 32 = 0
 *   line address % 64         = 0  (works for locals too)
 */
