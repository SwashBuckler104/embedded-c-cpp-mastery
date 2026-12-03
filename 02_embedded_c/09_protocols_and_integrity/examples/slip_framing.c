/*
 * slip_framing.c - SLIP (RFC 1055), the simplest way to cut a byte stream into packets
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
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g slip_framing.c -o slip_framing && ./slip_framing
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

int main(void) {
    printf("--- 1. Encode and decode a payload with special bytes ---\n");
    const uint8_t payload[] = {0x01, 0xC0, 0x02, 0xDB, 0x03};
    uint8_t enc[2 * sizeof payload + 2];
    size_t n = slip_encode(payload, sizeof payload, enc);
    printf("payload: 01 C0 02 DB 03\non wire: ");
    for (size_t i = 0; i < n; i++) {
        printf("%02X ", enc[i]);
    }
    printf("  (C0 -> DB DC, DB -> DB DD, END at both ends)\n");
    uint8_t dec[sizeof payload];
    int got = slip_decode(enc + 1, n - 1, dec); /* skip the leading END */
    printf("decoded %d bytes, same as the payload? %s\n", got,
           got == (int)sizeof payload && memcmp(dec, payload, sizeof payload) == 0 ? "yes" : "no");

    printf("\n--- 2. Worst-case overhead, and bad input ---\n");
    const uint8_t all_end[4] = {0xC0, 0xC0, 0xC0, 0xC0};
    uint8_t enc2[2 * sizeof all_end + 2];
    printf("4 bytes of C0 take %zu bytes on the wire\n",
           slip_encode(all_end, sizeof all_end, enc2));
    uint8_t buf[8];
    const uint8_t bad_escape[] = {0x01, 0xDB, 0x05, 0xC0};
    const uint8_t no_end[] = {0x01, 0x02};
    printf("decode 01 DB 05 C0 (bad escape) = %d\n",
           slip_decode(bad_escape, sizeof bad_escape, buf));
    printf("decode 01 02 (no END)           = %d\n", slip_decode(no_end, sizeof no_end, buf));
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. Encode and decode a payload with special bytes ---
 *   payload: 01 C0 02 DB 03
 *   on wire: C0 01 DB DC 02 DB DD 03 C0   (C0 -> DB DC, DB -> DB DD, END at both ends)
 *   decoded 5 bytes, same as the payload? yes
 *
 *   --- 2. Worst-case overhead, and bad input ---
 *   4 bytes of C0 take 10 bytes on the wire
 *   decode 01 DB 05 C0 (bad escape) = -1
 *   decode 01 02 (no END)           = -1
 */
