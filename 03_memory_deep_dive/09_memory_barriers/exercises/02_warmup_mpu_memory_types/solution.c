/*
 * Solution 02 - Memory types: the MPU attribute bits
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef enum {
    MEM_STRONGLY_ORDERED,
    MEM_DEVICE,
    MEM_NORMAL_WT,
    MEM_NORMAL_WB,
    MEM_NORMAL_NONCACHEABLE,
    MEM_NORMAL_WBWA
} mem_type_t;

/* ===================== SOLUTION ===================== */

typedef struct {
    uint8_t tex, c, b;
    bool always_shareable;
} encoding_t;

static const encoding_t kTable[] = {
    [MEM_STRONGLY_ORDERED] = {0, 0, 0, true},
    [MEM_DEVICE] = {0, 0, 1, true},
    [MEM_NORMAL_WT] = {0, 1, 0, false},
    [MEM_NORMAL_WB] = {0, 1, 1, false},
    [MEM_NORMAL_NONCACHEABLE] = {1, 0, 0, false},
    [MEM_NORMAL_WBWA] = {1, 1, 1, false},
};
#define NTYPES (sizeof kTable / sizeof kTable[0])

uint32_t mpu_type_bits(mem_type_t type, bool shareable) {
    const encoding_t e = kTable[type];
    const uint32_t s = (!e.always_shareable && shareable) ? 1u : 0u;
    return (uint32_t)e.tex << 19 | s << 18 | (uint32_t)e.c << 17 | (uint32_t)e.b << 16;
}

bool mpu_decode_type(uint32_t rasr, mem_type_t *type, bool *shareable) {
    const uint32_t tex = (rasr >> 19) & 7u, s = (rasr >> 18) & 1u, c = (rasr >> 17) & 1u,
                   b = (rasr >> 16) & 1u;
    for (size_t i = 0; i < NTYPES; i++) {
        if (kTable[i].tex == tex && kTable[i].c == c && kTable[i].b == b) {
            *type = (mem_type_t)i;
            *shareable = kTable[i].always_shareable || s != 0u;
            return true;
        }
    }
    return false;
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_encoding(void) {
    check_eq((uintmax_t)mpu_type_bits(MEM_STRONGLY_ORDERED, false), 0x00000000u, __LINE__);
    /* S ignored */
    check_eq((uintmax_t)mpu_type_bits(MEM_STRONGLY_ORDERED, true), 0x00000000u, __LINE__);
    check_eq((uintmax_t)mpu_type_bits(MEM_DEVICE, true), 0x00010000u, __LINE__);
    check_eq((uintmax_t)mpu_type_bits(MEM_NORMAL_WT, false), 0x00020000u, __LINE__);
    check_eq((uintmax_t)mpu_type_bits(MEM_NORMAL_WB, true), 0x00070000u, __LINE__);
    check_eq((uintmax_t)mpu_type_bits(MEM_NORMAL_NONCACHEABLE, false), 0x00080000u, __LINE__);
    check_eq((uintmax_t)mpu_type_bits(MEM_NORMAL_NONCACHEABLE, true), 0x000C0000u, __LINE__);
    check_eq((uintmax_t)mpu_type_bits(MEM_NORMAL_WBWA, false), 0x000B0000u, __LINE__);
}

static void test_decoding_round_trips(void) {
    for (int t = MEM_STRONGLY_ORDERED; t <= MEM_NORMAL_WBWA; t++) {
        for (int s = 0; s <= 1; s++) {
            mem_type_t got = MEM_DEVICE;
            bool sh = false;
            const uint32_t rasr = 0x13000019u | mpu_type_bits((mem_type_t)t, s != 0);
            if (!check(mpu_decode_type(rasr, &got, &sh), __LINE__)) return;
            check_eq((uintmax_t)got, (uintmax_t)((mem_type_t)t), __LINE__);
            check_eq((uintmax_t)sh, (uintmax_t)((t <= MEM_DEVICE) ? true : (s != 0)), __LINE__);
        }
    }
}

static void test_unknown_combinations(void) {
    mem_type_t t;
    bool sh;
    check(!mpu_decode_type(1u << 17 | 1u << 16 | 3u << 19, &t, &sh), __LINE__); /* TEX 011 */
    /* TEX 001, C 0, B 1 */
    check(!mpu_decode_type(1u << 16 | 1u << 19, &t, &sh), __LINE__);
}

int main(void) {
    run("encoding", test_encoding);
    run("decoding round trips", test_decoding_round_trips);
    run("unknown combinations", test_unknown_combinations);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
