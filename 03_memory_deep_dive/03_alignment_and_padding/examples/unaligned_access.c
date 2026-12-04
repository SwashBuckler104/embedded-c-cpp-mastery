/*
 * unaligned_access.c - reading a multi-byte value from any byte offset, portably
 *
 * The only portable way in C is memcpy (or assembling the bytes by hand).
 * GCC and Clang turn a fixed-size memcpy into a single load wherever the
 * target allows unaligned loads (x86, Cortex-M3/M4/M7 for LDR/LDRH), and into
 * byte loads where it doesn't (Cortex-M0, many DSPs). Casting the address to
 * uint32_t * instead is undefined behaviour: see demo_ub_misaligned_load.c.
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g unaligned_access.c -o unaligned_access && ./unaligned_access
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Defined at any alignment, and no strict-aliasing problem either. */
static uint32_t load_u32(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, sizeof v);
    return v;
}

/* GCC/Clang packed attribute: members at any offset, and the compiler emits
 * whatever access sequence is safe for the target. Fine for describing a wire
 * layout, but passing &rec.value on as a plain uint32_t * loses that
 * knowledge (GCC warns: -Waddress-of-packed-member). */
typedef struct __attribute__((packed)) {
    uint8_t id;
    uint32_t value;
    uint16_t crc;
} packed_rec_t;

int main(void) {
    printf("--- 1. memcpy reads a uint32_t at every offset ---\n");
    uint8_t buf[12];
    for (uint8_t i = 0; i < 12; i++) {
        buf[i] = (uint8_t)(0x10u + i);
    }
    for (unsigned off = 0; off <= 3; off++) {
        printf("offset %u: 0x%08X  (bytes %u..%u, little-endian)\n", off,
               (unsigned)load_u32(buf + off), off, off + 3);
    }

    printf("\n--- 2. A packed struct has no padding ---\n");
    printf("sizeof(packed_rec_t) = %zu  (1 + 4 + 2; unpacked it would be 12)\n",
           sizeof(packed_rec_t));
    const uint8_t wire[7] = {0x05, 0x78, 0x56, 0x34, 0x12, 0xCD, 0xAB};
    packed_rec_t r;
    memcpy(&r, wire, sizeof r);
    printf("id    = %u\n", (unsigned)r.id);
    printf("value = 0x%08X  (at offset 1: the compiler handles the misalignment)\n",
           (unsigned)r.value);
    printf("crc   = 0x%04X\n", (unsigned)r.crc);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. memcpy reads a uint32_t at every offset ---
 *   offset 0: 0x13121110  (bytes 0..3, little-endian)
 *   offset 1: 0x14131211  (bytes 1..4, little-endian)
 *   offset 2: 0x15141312  (bytes 2..5, little-endian)
 *   offset 3: 0x16151413  (bytes 3..6, little-endian)
 *
 *   --- 2. A packed struct has no padding ---
 *   sizeof(packed_rec_t) = 7  (1 + 4 + 2; unpacked it would be 12)
 *   id    = 5
 *   value = 0x12345678  (at offset 1: the compiler handles the misalignment)
 *   crc   = 0xABCD
 */
