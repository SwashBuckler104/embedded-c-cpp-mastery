/*
 * Solution 05 - Pack and unpack CAN signals (Intel and Motorola bit order)
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t start;
    uint8_t length;
    bool big_endian;
    bool is_signed;
} can_signal_t;

/* ===================== SOLUTION ===================== */

static unsigned msb_position(const can_signal_t *s) {
    return s->big_endian ? (unsigned)s->start : (unsigned)s->start + s->length - 1u;
}

static unsigned next_position(const can_signal_t *s, unsigned pos) {
    if (s->big_endian && pos % 8u == 0u) {
        return pos + 15u; /* bit 0 of a byte -> bit 7 of the next byte */
    }
    return pos - 1u;
}

int64_t can_get(const uint8_t data[8], const can_signal_t *s) {
    uint64_t v = 0;
    unsigned pos = msb_position(s);
    for (unsigned k = 0; k < s->length; k++) {
        v = (v << 1) | (((unsigned)data[pos / 8u] >> (pos % 8u)) & 1u);
        if (k + 1u < s->length) {
            pos = next_position(s, pos);
        }
    }
    if (s->is_signed && s->length < 64u && ((v >> (s->length - 1u)) & 1u)) {
        v |= ~0ull << s->length; /* sign-extend */
    }
    return (int64_t)v; /* two's complement on every supported compiler */
}

void can_set(uint8_t data[8], const can_signal_t *s, int64_t value) {
    const uint64_t v = (uint64_t)value;
    unsigned pos = msb_position(s);
    for (unsigned k = 0; k < s->length; k++) {
        const unsigned bit = s->length - 1u - k;
        const uint8_t mask = (uint8_t)(1u << (pos % 8u));
        if ((v >> bit) & 1u) {
            data[pos / 8u] |= mask;
        } else {
            data[pos / 8u] &= (uint8_t)~mask;
        }
        if (k + 1u < s->length) {
            pos = next_position(s, pos);
        }
    }
}

/* ============ CHECKS (same as exercise.c) ============ */

static int failures = 0;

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

static const uint8_t kFrame[8] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xAB, 0xCD, 0xEF};

static void test_intel_signals(void) {
    const uint8_t d[8] = {0x34, 0x12, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(d, &(can_signal_t){0, 16, false, false}), 0x1234, __LINE__);
    const uint8_t n[8] = {0xC0, 0xAB, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(n, &(can_signal_t){4, 12, false, false}), 0xABC, __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){13, 10, false, false}), 0x229, __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){0, 64, false, false}),
             (uintmax_t)((int64_t)0xEFCDAB8967452301ull), __LINE__);
}

static void test_motorola_signals(void) {
    const uint8_t d[8] = {0x12, 0x34, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(d, &(can_signal_t){7, 16, true, false}), 0x1234, __LINE__);
    const uint8_t n[8] = {0x0A, 0xBC, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(n, &(can_signal_t){3, 12, true, false}), 0xABC, __LINE__);
    /* crosses bytes 1-2 */
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){13, 10, true, false}), 0x234, __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){7, 64, true, false}), 0x0123456789ABCDEF,
             __LINE__);
}

static void test_signed_signals(void) {
    const uint8_t d[8] = {0, 0xFE, 0, 0, 0, 0, 0, 0};
    check_eq((uintmax_t)can_get(d, &(can_signal_t){8, 8, false, true}), (uintmax_t)(-2), __LINE__);
    check_eq((uintmax_t)can_get(d, &(can_signal_t){8, 8, false, false}), 254, __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){60, 4, false, true}), (uintmax_t)(-2),
             __LINE__);
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){39, 12, true, true}), (uintmax_t)(-1894),
             __LINE__);
    /* 1-bit signed */
    check_eq((uintmax_t)can_get(kFrame, &(can_signal_t){0, 1, false, true}), (uintmax_t)(-1),
             __LINE__);
}

static void test_set_writes_only_its_bits(void) {
    uint8_t d[8];
    memcpy(d, kFrame, 8);
    const can_signal_t moto = {13, 10, true, false};
    can_set(d, &moto, 0x15A);
    check_eq((uintmax_t)can_get(d, &moto), 0x15A, __LINE__);
    check_eq((uintmax_t)d[0], 0x01, __LINE__);
    /* bits 7..6 of byte 1 untouched */
    check_eq((uintmax_t)(d[1] & 0xC0), (uintmax_t)(0x23 & 0xC0), __LINE__);
    /* bits 3..0 of byte 2 untouched */
    check_eq((uintmax_t)(d[2] & 0x0F), (uintmax_t)(0x45 & 0x0F), __LINE__);
    check_mem(d + 3, kFrame + 3, 5, __LINE__);

    const can_signal_t intel = {4, 12, false, true};
    memcpy(d, kFrame, 8);
    can_set(d, &intel, -100);
    check_eq((uintmax_t)can_get(d, &intel), (uintmax_t)(-100), __LINE__);
    check_eq((uintmax_t)(d[0] & 0x0F), 0x01, __LINE__);
    check_mem(d + 2, kFrame + 2, 6, __LINE__);
}

static void test_round_trips(void) {
    uint8_t d[8] = {0};
    const can_signal_t sigs[] = {
        {0, 64, false, false}, {7, 64, true, false}, {33, 7, false, true}, {38, 19, true, true},
    };
    const int64_t vals[] = {(int64_t)0x8000000000000001ull, 0x7EDCBA9876543210, -64, -200000};
    for (unsigned i = 0; i < 4; i++) {
        memset(d, 0xA5, sizeof d);
        can_set(d, &sigs[i], vals[i]);
        check_eq((uintmax_t)can_get(d, &sigs[i]), (uintmax_t)vals[i], __LINE__);
    }
}

int main(void) {
    run("intel signals", test_intel_signals);
    run("motorola signals", test_motorola_signals);
    run("signed signals", test_signed_signals);
    run("set writes only its bits", test_set_writes_only_its_bits);
    run("round trips", test_round_trips);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
