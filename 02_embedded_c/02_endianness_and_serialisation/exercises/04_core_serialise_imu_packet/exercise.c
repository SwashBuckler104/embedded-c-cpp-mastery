/*
 * Exercise 04 - core (25-35 min) - Serialise an IMU packet to a fixed wire format
 *
 * An IMU streams packets to a companion computer over UART. The wire format is fixed,
 * big-endian, with no padding:
 *
 *   Offset  Size  Field         Encoding
 *   0       1     sync          always 0xA5
 *   1       2     seq           uint16
 *   3       4     timestamp_us  uint32
 *   7       6     gyro[3]       3 × int16 (two's complement), in units of 0.01 deg/s
 *   13      4     temp_c        IEEE-754 binary32 float
 *   17      1     checksum      XOR of bytes 0..16
 *
 * Total: 18 bytes.
 *
 *     typedef struct {
 *         uint16_t seq;
 *         uint32_t timestamp_us;
 *         int16_t gyro[3];
 *         float temp_c;
 *     } imu_packet_t;
 *
 *     #define IMU_WIRE_SIZE 18u
 *     // Returns IMU_WIRE_SIZE, or 0 if out_size < IMU_WIRE_SIZE (nothing written).
 *     size_t imu_pack(const imu_packet_t *p, uint8_t *out, size_t out_size);
 *     // Returns true if sync and checksum are valid (then fills *p); false otherwise.
 *     bool imu_unpack(const uint8_t *in, size_t in_size, imu_packet_t *p);
 *
 * RULES
 *   - No memcpy of the struct and no packed structs: field by field.
 *   - Signed and float fields go through their bit patterns. Use memcpy between float and
 *     uint32_t, never a pointer cast. Convert int16_t to uint16_t for the bits.
 *   - Works for any alignment of out/in.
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
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint16_t seq;
    uint32_t timestamp_us;
    int16_t gyro[3];
    float temp_c;
} imu_packet_t;
#define IMU_WIRE_SIZE 18u

/* ===================== YOUR CODE ===================== */

size_t imu_pack(const imu_packet_t *p, uint8_t *out, size_t out_size) {
    (void)p;
    (void)out;
    (void)out_size;
    return 0; /* TODO */
}

bool imu_unpack(const uint8_t *in, size_t in_size, imu_packet_t *p) {
    (void)in;
    (void)in_size;
    (void)p;
    return false; /* TODO */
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

/*
 * HINTS (read one at a time)
 *
 * 1. Write small put_be16/put_be32/get_be16/get_be32 helpers first (exercise 03).
 *
 * 2. (uint16_t)g for a negative int16_t g is well defined (modular conversion to unsigned). Going
 *    back, (int16_t)u for u > 32767 is implementation-defined, so memcpy the bits, or compute
 *    (int32_t)u - 65536.
 *
 * 3. float to bits: uint32_t bits; memcpy(&bits, &p->temp_c, 4);.
 *
 * FOLLOW-UP QUESTIONS
 *   - Why is sizeof(imu_packet_t) not 17 or 18? Print it.
 *   - How would you version this format so old receivers survive a new field?
 *   - XOR checksum vs CRC-16: what errors does each catch?
 */
