/*
 * Exercise 06 - core (15 min) - Find the bug: the Modbus master that only talks to itself
 *
 * A Modbus RTU master reads holding registers from a sensor on an RS-485 bus. The unit tests,
 * which build a request and check it with the same code, all pass. On the bus, every sensor
 * ignores every request, and every reply is rejected as corrupt.
 *
 * A Modbus RTU frame is slave address | function | data | CRC. The 16-bit fields in the data
 * (register address, count) are big-endian. The CRC is CRC-16/MODBUS (reflected polynomial
 * 0xA001, initial value 0xFFFF), computed over everything before it.
 *
 *     uint16_t modbus_crc16(const uint8_t *p, size_t n);
 *
 *     // Function 0x03 request: slave, 0x03, first register (2 bytes), count (2 bytes), CRC (2
 *     // bytes). Returns 8.
 *     size_t modbus_read_holding(uint8_t slave, uint16_t first_reg, uint16_t count,
 *                                uint8_t out[8]);
 *
 *     // True if the frame is at least 4 bytes and its last two bytes are the right CRC.
 *     bool modbus_frame_ok(const uint8_t *frame, size_t n);
 *
 * The checks now includes frames captured from real devices. Find the bug in exercise.c.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ===================== YOUR CODE ===================== */

uint16_t modbus_crc16(const uint8_t *p, size_t n) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0; i < n; i++) {
        crc ^= p[i];
        for (int b = 0; b < 8; b++) {
            crc = (crc & 1u) ? (uint16_t)((crc >> 1) ^ 0xA001u) : (uint16_t)(crc >> 1);
        }
    }
    return crc;
}

static void put_be16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

size_t modbus_read_holding(uint8_t slave, uint16_t first_reg, uint16_t count, uint8_t out[8]) {
    out[0] = slave;
    out[1] = 0x03;
    put_be16(&out[2], first_reg);
    put_be16(&out[4], count);
    put_be16(&out[6], modbus_crc16(out, 6));
    return 8;
}

bool modbus_frame_ok(const uint8_t *frame, size_t n) {
    if (n < 4u) {
        return false;
    }
    const uint16_t crc = modbus_crc16(frame, n - 2u);
    return frame[n - 2u] == (uint8_t)(crc >> 8) && frame[n - 1u] == (uint8_t)crc;
}

/* ============ CHECKS (no need to edit below) ============ */

static int failures = 0;

static int check(int ok, int line) {
    if (!ok) {
        printf("      line %d: check failed\n", line);
        failures++;
    }
    return ok;
}

static int check_eq(uintmax_t got, uintmax_t want, int line) {
    if (got != want) {
        printf("      line %d: got %jd, expected %jd\n", line, (intmax_t)got, (intmax_t)want);
        failures++;
        return 0;
    }
    return 1;
}

static int check_mem(const void *got, const void *want, size_t n, int line) {
    const unsigned char *g = (const unsigned char *)got;
    const unsigned char *w = (const unsigned char *)want;
    for (size_t i = 0; i < n; i++) {
        if (g[i] != w[i]) {
            printf("      line %d: byte %zu is 0x%02X, expected 0x%02X\n", line, i, (unsigned)g[i],
                   (unsigned)w[i]);
            failures++;
            return 0;
        }
    }
    return 1;
}

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_loopback(void) {
    uint8_t req[8];
    if (!check_eq((uintmax_t)modbus_read_holding(0x01, 0x0000, 10, req), 8u, __LINE__)) return;
    check(modbus_frame_ok(req, 8), __LINE__);
    req[3] ^= 0x01u;
    check(!modbus_frame_ok(req, 8), __LINE__);
    check(!modbus_frame_ok(req, 3), __LINE__);
}

static void test_crc_check_value(void) {
    check_eq((uintmax_t)modbus_crc16((const uint8_t *)"123456789", 9), 0x4B37u, __LINE__);
}

static void test_requests_match_real_devices(void) {
    uint8_t req[8];
    modbus_read_holding(0x11, 0x006B, 3, req);
    static const uint8_t want1[] = {0x11, 0x03, 0x00, 0x6B, 0x00, 0x03, 0x76, 0x87};
    check_mem(req, want1, 8, __LINE__);
    modbus_read_holding(0x01, 0x0000, 10, req);
    static const uint8_t want2[] = {0x01, 0x03, 0x00, 0x00, 0x00, 0x0A, 0xC5, 0xCD};
    check_mem(req, want2, 8, __LINE__);
}

static void test_replies_from_real_devices_are_accepted(void) {
    /* a reply with three registers: 0xAE41, 0x5652, 0x4340 */
    static const uint8_t reply[] = {
        0x11, 0x03, 0x06, 0xAE, 0x41, 0x56, 0x52, 0x43, 0x40, 0x49, 0xAD,
    };
    check(modbus_frame_ok(reply, sizeof reply), __LINE__);
    /* a write-single-register echo */
    static const uint8_t echo[] = {0x01, 0x06, 0x00, 0x01, 0x00, 0x03, 0x98, 0x0B};
    check(modbus_frame_ok(echo, sizeof echo), __LINE__);
    uint8_t bad[sizeof reply];
    memcpy(bad, reply, sizeof bad);
    bad[5] ^= 0x80u;
    check(!modbus_frame_ok(bad, sizeof bad), __LINE__);
}

int main(void) {
    run("loopback", test_loopback);
    run("crc check value", test_crc_check_value);
    run("requests match real devices", test_requests_match_real_devices);
    run("replies from real devices are accepted", test_replies_from_real_devices_are_accepted);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. A request for 3 registers from 0x006B on slave 0x11 is, on the wire, 11 03 00 6B 00 03 76 87.
 *    What CRC value does modbus_crc16 return for the first six bytes?
 *
 * 2. Modbus sends its data fields big-endian, but the CRC low byte first. Code that writes and
 *    checks the CRC with the same wrong order passes every loopback test.
 */
