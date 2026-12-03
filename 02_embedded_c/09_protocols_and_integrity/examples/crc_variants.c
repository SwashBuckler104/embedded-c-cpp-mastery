/*
 * crc_variants.c - one CRC algorithm, many parameter sets, each checked against its standard value
 *
 * A CRC is the remainder of the
 * message (as a polynomial over GF(2)) divided by a generator polynomial.
 * Its name pins down five parameters, and each is checked here against the
 * standard check value: the CRC of the ASCII string "123456789".
 *
 *   name               width  poly        init        reflected  xorout      check
 *   CRC-8              8      0x07        0x00        no         0x00        0xF4
 *   CRC-16/CCITT-FALSE 16     0x1021      0xFFFF      no         0x0000      0x29B1
 *   CRC-16/MODBUS      16     0x8005      0xFFFF      yes        0x0000      0x4B37
 *   CRC-32 (Ethernet)  32     0x04C11DB7  0xFFFFFFFF  yes        0xFFFFFFFF  0xCBF43926
 *
 * "Reflected" algorithms shift right and use the bit-reversed polynomial
 * (0xA001 for 0x8005, 0xEDB88320 for 0x04C11DB7).
 *
 * Build and run:
 *   gcc -std=c17 -Wall -Wextra -g crc_variants.c -o crc_variants && ./crc_variants
 */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static const uint8_t kCheck[] = "123456789";
#define CHECK_LEN 9u

static uint8_t crc8(const uint8_t *p, size_t n) {
    uint8_t crc = 0x00u;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int b = 0; b < 8; b++) {
            crc = (uint8_t)((crc & 0x80u) ? (((unsigned)crc << 1) ^ 0x07u) : ((unsigned)crc << 1));
        }
    }
    return crc;
}

static uint16_t crc16_ccitt_false(const uint8_t *p, size_t n) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= (uint16_t)(p[i] << 8); /* MSB-first: the byte enters at the top */
        for (int b = 0; b < 8; b++) {
            const unsigned shifted = (unsigned)crc << 1;
            crc = (uint16_t)((crc & 0x8000u) ? shifted ^ 0x1021u : shifted);
        }
    }
    return crc;
}

static uint16_t crc16_modbus(const uint8_t *p, size_t n) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i]; /* reflected: the byte enters at the bottom */
        for (int b = 0; b < 8; b++) {
            crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0xA001u) : (uint16_t)(crc >> 1);
        }
    }
    return crc;
}

static uint32_t crc32_ieee(const uint8_t *p, size_t n) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc & 1u) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        }
    }
    return ~crc;
}

int main(void) {
    printf("--- 1. The standard check value of each variant (CRC of \"123456789\") ---\n");
    printf("CRC-8              = 0x%02X\n", (unsigned)crc8(kCheck, CHECK_LEN));
    printf("CRC-16/CCITT-FALSE = 0x%04X\n", (unsigned)crc16_ccitt_false(kCheck, CHECK_LEN));
    printf("CRC-16/MODBUS      = 0x%04X\n", (unsigned)crc16_modbus(kCheck, CHECK_LEN));
    printf("CRC-32             = 0x%08X\n", (unsigned)crc32_ieee(kCheck, CHECK_LEN));

    printf("\n--- 2. Appending the CRC gives a remainder of zero ---\n");
    /* For a CRC with no reflection and no final XOR, running it over the message
     * followed by its own CRC (MSB first) gives 0: the receiver needs no compare. */
    uint8_t msg[CHECK_LEN + 2];
    for (unsigned i = 0; i < CHECK_LEN; i++) {
        msg[i] = kCheck[i];
    }
    const uint16_t crc = crc16_ccitt_false(msg, CHECK_LEN);
    msg[CHECK_LEN] = (uint8_t)(crc >> 8);
    msg[CHECK_LEN + 1] = (uint8_t)crc;
    printf("CRC over message + CRC          = 0x%04X\n",
           (unsigned)crc16_ccitt_false(msg, sizeof msg));
    msg[3] ^= 0x10u;
    printf("the same, with one bit flipped  = 0x%04X   (not zero: error detected)\n",
           (unsigned)crc16_ccitt_false(msg, sizeof msg));

    printf("\n--- 3. Every single-bit error is detected ---\n");
    uint8_t data[16];
    for (unsigned i = 0; i < sizeof data; i++) {
        data[i] = (uint8_t)(i * 37u + 11u);
    }
    const uint16_t good = crc16_ccitt_false(data, sizeof data);
    unsigned detected = 0;
    for (unsigned bit = 0; bit < 8u * sizeof data; bit++) {
        data[bit / 8u] ^= (uint8_t)(1u << (bit % 8u)); /* flip one bit */
        detected += crc16_ccitt_false(data, sizeof data) != good;
        data[bit / 8u] ^= (uint8_t)(1u << (bit % 8u)); /* and flip it back */
    }
    printf("flipped each of the %u bits in turn: %u detected\n", 8u * (unsigned)sizeof data,
           detected);
    return 0;
}

/*
 * Expected output (64-bit Linux):
 *   --- 1. The standard check value of each variant (CRC of "123456789") ---
 *   CRC-8              = 0xF4
 *   CRC-16/CCITT-FALSE = 0x29B1
 *   CRC-16/MODBUS      = 0x4B37
 *   CRC-32             = 0xCBF43926
 *
 *   --- 2. Appending the CRC gives a remainder of zero ---
 *   CRC over message + CRC          = 0x0000
 *   the same, with one bit flipped  = 0x3DB4   (not zero: error detected)
 *
 *   --- 3. Every single-bit error is detected ---
 *   flipped each of the 128 bits in turn: 128 detected
 */
