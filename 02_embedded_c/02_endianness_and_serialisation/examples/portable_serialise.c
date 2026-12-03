/*
 * portable_serialise.c - put values on the wire byte by byte, never by copying structs
 *
 * Build and take apart each value with shifts. The code is the same on
 * little- and big-endian machines, skips struct padding, and works at any
 * buffer alignment.
 *
 *   telemetry_t in RAM (12 bytes, with padding)   wire format (7 bytes)
 *   | id | pad | temp_milli_c | flags | pad |      | id lo | id hi | temp x4 | flags |
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g portable_serialise.c -o portable_serialise && ./portable_serialise
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void put_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}
static void put_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)(v >> 24);
}
static uint16_t get_le16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t get_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

typedef struct {
    uint16_t id;
    int32_t temp_milli_c;
    uint8_t flags;
} telemetry_t; /* sizeof is 12 on most ABIs (padding!), the wire format is 7 bytes */

#define TELEMETRY_WIRE_SIZE 7u

static size_t telemetry_pack(const telemetry_t *t, uint8_t out[TELEMETRY_WIRE_SIZE]) {
    put_le16(&out[0], t->id);
    put_le32(&out[2], (uint32_t)t->temp_milli_c); /* two's complement bits, well defined */
    out[6] = t->flags;
    return TELEMETRY_WIRE_SIZE;
}

static telemetry_t telemetry_unpack(const uint8_t in[TELEMETRY_WIRE_SIZE]) {
    telemetry_t t;
    t.id = get_le16(&in[0]);
    const uint32_t raw = get_le32(&in[2]);
    memcpy(&t.temp_milli_c, &raw, sizeof raw); /* reinterpret bits: no impl-defined conversion */
    t.flags = in[6];
    return t;
}

int main(void) {
    printf("--- 1. Pack, look at the wire bytes, unpack ---\n");
    const telemetry_t sent = {0x0102u, -12345, 0x81u};
    uint8_t wire[TELEMETRY_WIRE_SIZE];
    size_t n = telemetry_pack(&sent, wire);
    printf("packed %zu bytes:", n);
    for (size_t i = 0; i < n; i++) {
        printf(" %02X", wire[i]);
    }
    printf("   (id 0x0102 little-endian, then -12345, then flags)\n");
    const telemetry_t got = telemetry_unpack(wire);
    printf("unpacked: id = 0x%04X, temp_milli_c = %d, flags = 0x%02X\n", (unsigned)got.id,
           (int)got.temp_milli_c, (unsigned)got.flags);
    /* The padding is why copying the struct onto the wire would be wrong. */
    printf("sizeof(telemetry_t) = %zu, wire size = %u\n", sizeof(telemetry_t),
           TELEMETRY_WIRE_SIZE);

    printf("\n--- 2. Any alignment is fine ---\n");
    uint8_t stream[16] = {0};
    put_le32(&stream[3], 0xCAFEF00Du); /* an odd offset: byte access needs no alignment */
    printf("get_le32(&stream[3]) = 0x%08X\n", (unsigned)get_le32(&stream[3]));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Pack, look at the wire bytes, unpack ---
 *   packed 7 bytes: 02 01 C7 CF FF FF 81   (id 0x0102 little-endian, then -12345, then flags)
 *   unpacked: id = 0x0102, temp_milli_c = -12345, flags = 0x81
 *   sizeof(telemetry_t) = 12, wire size = 7
 *
 *   --- 2. Any alignment is fine ---
 *   get_le32(&stream[3]) = 0xCAFEF00D
 */
