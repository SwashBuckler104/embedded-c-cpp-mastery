/*
 * SLIP (RFC 1055): the simplest way to cut a byte stream into packets.
 *
 *   END = 0xC0 marks the end of a packet (and, sent first, flushes line noise)
 *   ESC = 0xDB starts an escape:  data 0xC0 -> DB DC,  data 0xDB -> DB DD
 *
 *   payload:  01 C0 02 DB 03
 *   on wire:  C0 01 DB DC 02 DB DD 03 C0
 *
 * A receiver that loses sync just waits for the next END. The cost is a
 * variable overhead: up to 2x for a payload made entirely of C0 or DB bytes.
 * COBS (exercise 04) bounds the overhead at one byte in 254.
 */
#include <stddef.h>
#include <stdint.h>

#include "emb_test.h"

#define SLIP_END 0xC0u
#define SLIP_ESC 0xDBu
#define SLIP_ESC_END 0xDCu
#define SLIP_ESC_ESC 0xDDu

/* out must hold 2 * n + 2 bytes. Returns the encoded length. */
static size_t slip_encode(const uint8_t *in, size_t n, uint8_t *out) {
    size_t o = 0;
    out[o++] = SLIP_END;
    for (size_t i = 0; i < n; i++) {
        if (in[i] == SLIP_END) {
            out[o++] = SLIP_ESC;
            out[o++] = SLIP_ESC_END;
        } else if (in[i] == SLIP_ESC) {
            out[o++] = SLIP_ESC;
            out[o++] = SLIP_ESC_ESC;
        } else {
            out[o++] = in[i];
        }
    }
    out[o++] = SLIP_END;
    return o;
}

/* Decodes one packet from a buffer that starts after an END. Returns the payload length, or -1 on
 * a bad escape or missing END. */
static int slip_decode(const uint8_t *in, size_t n, uint8_t *out) {
    size_t o = 0;
    for (size_t i = 0; i < n; i++) {
        uint8_t b = in[i];
        if (b == SLIP_END) {
            return (int)o;
        }
        if (b == SLIP_ESC) {
            if (++i == n) {
                return -1;
            }
            if (in[i] == SLIP_ESC_END) {
                b = SLIP_END;
            } else if (in[i] == SLIP_ESC_ESC) {
                b = SLIP_ESC;
            } else {
                return -1;
            }
        }
        out[o++] = b;
    }
    return -1;
}

TEST(round_trip_with_special_bytes) {
    const uint8_t payload[] = {0x01, 0xC0, 0x02, 0xDB, 0x03};
    const uint8_t wire[] = {0xC0, 0x01, 0xDB, 0xDC, 0x02, 0xDB, 0xDD, 0x03, 0xC0};
    uint8_t enc[2 * sizeof payload + 2];
    REQUIRE_EQ(slip_encode(payload, sizeof payload, enc), sizeof wire);
    CHECK_MEM(enc, wire, sizeof wire);
    uint8_t dec[sizeof payload];
    REQUIRE_EQ(slip_decode(enc + 1, sizeof wire - 1, dec), (int)sizeof payload);
    CHECK_MEM(dec, payload, sizeof payload);
}

TEST(worst_case_overhead_and_errors) {
    const uint8_t all_end[4] = {0xC0, 0xC0, 0xC0, 0xC0};
    uint8_t enc[2 * sizeof all_end + 2];
    CHECK_EQ(slip_encode(all_end, sizeof all_end, enc), 10u); /* 4 bytes -> 10 on the wire */
    uint8_t dec[8];
    const uint8_t bad_escape[] = {0x01, 0xDB, 0x05, 0xC0};
    CHECK_EQ(slip_decode(bad_escape, sizeof bad_escape, dec), -1);
    const uint8_t no_end[] = {0x01, 0x02};
    CHECK_EQ(slip_decode(no_end, sizeof no_end, dec), -1);
}
