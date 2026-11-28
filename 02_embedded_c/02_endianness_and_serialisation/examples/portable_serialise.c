/*
 * portable_serialise.c - the endian-agnostic way: never copy structs onto
 * the wire. Assemble and disassemble values byte by byte with shifts. The
 * code is identical on little- and big-endian hosts, ignores padding, and is
 * safe at any buffer alignment.
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "emb_test.h"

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

TEST(round_trip_and_wire_bytes) {
    const telemetry_t sent = {0x0102u, -12345, 0x81u};
    uint8_t wire[TELEMETRY_WIRE_SIZE];
    CHECK_EQ(telemetry_pack(&sent, wire), 7);
    const uint8_t want[7] = {0x02, 0x01, 0xC7, 0xCF, 0xFF, 0xFF, 0x81};
    CHECK_MEM(wire, want, 7);
    const telemetry_t got = telemetry_unpack(wire);
    CHECK_EQ(got.id, sent.id);
    CHECK_EQ(got.temp_milli_c, sent.temp_milli_c);
    CHECK_EQ(got.flags, sent.flags);
    CHECK(sizeof(telemetry_t) > TELEMETRY_WIRE_SIZE); /* padding is why memcpy(struct) is wrong */
}

TEST(unaligned_buffer_is_fine) {
    uint8_t stream[16] = {0};
    put_le32(&stream[3], 0xCAFEF00Du); /* odd offset: no alignment requirement */
    CHECK_EQ(get_le32(&stream[3]), 0xCAFEF00Du);
}
