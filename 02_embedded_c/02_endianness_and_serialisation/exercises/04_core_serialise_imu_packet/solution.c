/*
 * Solution 04 - Serialise an IMU packet to a fixed wire format
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint16_t seq;
    uint32_t timestamp_us;
    int16_t gyro[3];
    float temp_c;
} imu_packet_t;
#define IMU_WIRE_SIZE 18u

/* ===================== SOLUTION ===================== */

static void put_be16(uint8_t *b, uint16_t v) {
    b[0] = (uint8_t)(v >> 8);
    b[1] = (uint8_t)(v & 0xFFu);
}
static void put_be32(uint8_t *b, uint32_t v) {
    b[0] = (uint8_t)(v >> 24);
    b[1] = (uint8_t)((v >> 16) & 0xFFu);
    b[2] = (uint8_t)((v >> 8) & 0xFFu);
    b[3] = (uint8_t)(v & 0xFFu);
}
static uint16_t get_be16(const uint8_t *b) { return (uint16_t)((b[0] << 8) | b[1]); }
static uint32_t get_be32(const uint8_t *b) {
    return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | b[3];
}
static uint8_t xor_sum(const uint8_t *b, size_t n) {
    uint8_t x = 0;
    for (size_t i = 0; i < n; i++) {
        x ^= b[i];
    }
    return x;
}

size_t imu_pack(const imu_packet_t *p, uint8_t *out, size_t out_size) {
    if (out_size < IMU_WIRE_SIZE) {
        return 0;
    }
    out[0] = 0xA5u;
    put_be16(&out[1], p->seq);
    put_be32(&out[3], p->timestamp_us);
    for (size_t i = 0; i < 3; i++) {
        put_be16(&out[7 + 2 * i], (uint16_t)p->gyro[i]); /* modular: defined */
    }
    uint32_t bits;
    memcpy(&bits, &p->temp_c, sizeof bits);
    put_be32(&out[13], bits);
    out[17] = xor_sum(out, 17);
    return IMU_WIRE_SIZE;
}

bool imu_unpack(const uint8_t *in, size_t in_size, imu_packet_t *p) {
    if (in_size < IMU_WIRE_SIZE || in[0] != 0xA5u || xor_sum(in, 17) != in[17]) {
        return false;
    }
    p->seq = get_be16(&in[1]);
    p->timestamp_us = get_be32(&in[3]);
    for (size_t i = 0; i < 3; i++) {
        const uint16_t u = get_be16(&in[7 + 2 * i]);
        memcpy(&p->gyro[i], &u, sizeof u); /* reinterpret, no impl-defined conversion */
    }
    const uint32_t bits = get_be32(&in[13]);
    memcpy(&p->temp_c, &bits, sizeof bits);
    return true;
}

/* ============ CHECKS (same as exercise.c) ============ */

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

static const imu_packet_t kPkt = {0x1234u, 0xDEADBEEFu, {-1, 300, -32768}, 25.5f};

static void test_exact_wire_bytes(void) {
    uint8_t out[IMU_WIRE_SIZE];
    if (!check_eq((uintmax_t)imu_pack(&kPkt, out, sizeof out), 18, __LINE__)) return;
    /* 25.5f = 0x41CC0000 */
    const uint8_t want[17] = {0xA5, 0x12, 0x34, 0xDE, 0xAD, 0xBE, 0xEF, 0xFF, 0xFF,
                              0x01, 0x2C, 0x80, 0x00, 0x41, 0xCC, 0x00, 0x00};
    check_mem(out, want, 17, __LINE__);
    uint8_t x = 0;
    for (int i = 0; i < 17; i++) {
        x ^= want[i];
    }
    check_eq((uintmax_t)out[17], (uintmax_t)x, __LINE__);
}

static void test_round_trip_at_odd_alignment(void) {
    uint8_t *raw = malloc(IMU_WIRE_SIZE + 1);
    if (!check(raw != NULL, __LINE__)) return;
    uint8_t *buf = raw + 1;
    if (!check_eq((uintmax_t)imu_pack(&kPkt, buf, IMU_WIRE_SIZE), 18, __LINE__)) return;
    imu_packet_t got;
    memset(&got, 0, sizeof got);
    check(imu_unpack(buf, IMU_WIRE_SIZE, &got), __LINE__);
    check_eq((uintmax_t)got.seq, (uintmax_t)kPkt.seq, __LINE__);
    check_eq((uintmax_t)got.timestamp_us, (uintmax_t)kPkt.timestamp_us, __LINE__);
    check_eq((uintmax_t)got.gyro[0], (uintmax_t)(-1), __LINE__);
    check_eq((uintmax_t)got.gyro[1], 300, __LINE__);
    check_eq((uintmax_t)got.gyro[2], (uintmax_t)(-32768), __LINE__);
    check(got.temp_c == 25.5f, __LINE__);
    free(raw);
}

static void test_rejects_bad_input(void) {
    uint8_t buf[IMU_WIRE_SIZE];
    check_eq((uintmax_t)imu_pack(&kPkt, buf, 17), 0, __LINE__);
    if (!check_eq((uintmax_t)imu_pack(&kPkt, buf, sizeof buf), 18, __LINE__)) return;
    imu_packet_t got;
    check(!imu_unpack(buf, 17, &got), __LINE__);
    buf[5] ^= 0x10u; /* corrupt one bit */
    check(!imu_unpack(buf, sizeof buf, &got), __LINE__);
    buf[5] ^= 0x10u;
    buf[0] = 0x5A; /* bad sync */
    check(!imu_unpack(buf, sizeof buf, &got), __LINE__);
}

int main(void) {
    run("exact wire bytes", test_exact_wire_bytes);
    run("round trip at odd alignment", test_round_trip_at_odd_alignment);
    run("rejects bad input", test_rejects_bad_input);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
