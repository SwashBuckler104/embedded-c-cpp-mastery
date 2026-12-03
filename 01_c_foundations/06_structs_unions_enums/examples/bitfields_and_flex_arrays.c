/*
 * bitfields_and_flex_arrays.c - bit-fields for packing flags, flexible arrays for payloads
 *
 * Bit-fields pack small values into one word of RAM. But their layout (which
 * bit comes first, the unit size, whether a field may straddle two units) is
 * implementation-defined, so never use them to describe hardware registers
 * or wire formats: use shifts and masks for those.
 *
 * A flexible array member (uint8_t data[] as the last member) puts a
 * variable-length payload right after a struct's fixed fields.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g bitfields_and_flex_arrays.c -o bitfields_and_flex_arrays && ./bitfields_and_flex_arrays
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned armed : 1;
    unsigned mode : 3; /* 0..7 */
    unsigned fault_code : 4;
    unsigned spare : 8;
} status_bits_t;

typedef struct {
    uint16_t id;
    uint16_t len;
    uint8_t data[]; /* flexible array member: no storage of its own */
} packet_t;

#define ST_ARMED (1u << 0)
#define ST_MODE_SHIFT 1u
#define ST_MODE_MASK (0x7u << ST_MODE_SHIFT)

int main(void) {
    printf("--- 1. Bit-fields pack flags ---\n");
    status_bits_t s = {.armed = 1, .mode = 5, .fault_code = 9};
    printf("mode = %u\n", (unsigned)s.mode);
    s.mode = 7;
    printf("mode = %u after s.mode = 7\n", (unsigned)s.mode);
    printf("sizeof s = %zu   (16 bits used, in one 4-byte unsigned)\n", sizeof s);
    /* Which bit holds armed? GCC and Clang on little-endian targets: bit 0. On
     * big-endian targets usually the top bit. The standard leaves it open. */
    unsigned raw;
    memcpy(&raw, &s, sizeof raw);
    printf("raw bits = 0x%04X   (armed in bit 0: true on this PC, not guaranteed)\n", raw);

    printf("\n--- 2. Masks: the portable alternative ---\n");
    uint32_t reg = 0;
    reg |= ST_ARMED;
    reg = (reg & ~ST_MODE_MASK) | ((5u << ST_MODE_SHIFT) & ST_MODE_MASK);
    printf("reg = 0x%X   (the same bits, defined by you, on every compiler)\n", (unsigned)reg);

    printf("\n--- 3. A flexible array member ---\n");
    printf("sizeof(packet_t) = %zu   (data[] adds nothing)\n", sizeof(packet_t));
    const uint8_t payload[] = {1, 2, 3, 4, 5};
    packet_t *p = malloc(offsetof(packet_t, data) + sizeof payload);
    if (p == NULL) {
        return 1;
    }
    p->id = 7;
    p->len = sizeof payload;
    memcpy(p->data, payload, sizeof payload);
    printf("allocated %zu bytes; p->len = %u, p->data[4] = %u\n",
           offsetof(packet_t, data) + sizeof payload, (unsigned)p->len, (unsigned)p->data[4]);
    free(p);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Bit-fields pack flags ---
 *   mode = 5
 *   mode = 7 after s.mode = 7
 *   sizeof s = 4   (16 bits used, in one 4-byte unsigned)
 *   raw bits = 0x009F   (armed in bit 0: true on this PC, not guaranteed)
 *
 *   --- 2. Masks: the portable alternative ---
 *   reg = 0xB   (the same bits, defined by you, on every compiler)
 *
 *   --- 3. A flexible array member ---
 *   sizeof(packet_t) = 4   (data[] adds nothing)
 *   allocated 9 bytes; p->len = 5, p->data[4] = 5
 */
