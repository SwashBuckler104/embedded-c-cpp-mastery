/*
 * Exercise 02 - warm-up (15-20 min) - Memory types: the MPU attribute bits
 *
 * Whether the core may reorder, merge, buffer or cache accesses to an address depends on its
 * memory type, set by the MPU (or the default memory map when the MPU is off). Peripherals are
 * Device memory: accesses aren't cached or speculated, and stay in order. RAM and flash are
 * Normal memory: cacheable, and accesses may be reordered, which is what barriers are for.
 *
 * On ARMv7-M the type is encoded in the RASR fields TEX[21:19], S[18], C[17] and B[16]:
 *
 *   Memory type                                   TEX  C  B  Shareable bit S
 *   Strongly-ordered                              000  0  0  ignored (always shareable)
 *   Device (shareable)                            000  0  1  ignored (always shareable)
 *   Normal, write-through, no write-allocate      000  1  0  as requested
 *   Normal, write-back, no write-allocate         000  1  1  as requested
 *   Normal, non-cacheable                         001  0  0  as requested
 *   Normal, write-back, read- and write-allocate  001  1  1  as requested
 *
 *     typedef enum { MEM_STRONGLY_ORDERED, MEM_DEVICE, MEM_NORMAL_WT, MEM_NORMAL_WB,
 *                    MEM_NORMAL_NONCACHEABLE, MEM_NORMAL_WBWA } mem_type_t;
 *
 *     // The TEX/S/C/B bits in RASR position (other bits 0). S is 0 for the two types that ignore
 *     // it.
 *     uint32_t mpu_type_bits(mem_type_t type, bool shareable);
 *
 *     // Decode RASR's TEX/C/B into a type; false if the combination isn't in the table.
 *     // *shareable is true for the always-shareable types, otherwise the S bit.
 *     bool mpu_decode_type(uint32_t rasr, mem_type_t *type, bool *shareable);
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

typedef enum {
    MEM_STRONGLY_ORDERED,
    MEM_DEVICE,
    MEM_NORMAL_WT,
    MEM_NORMAL_WB,
    MEM_NORMAL_NONCACHEABLE,
    MEM_NORMAL_WBWA
} mem_type_t;

/* ===================== YOUR CODE ===================== */

uint32_t mpu_type_bits(mem_type_t type, bool shareable) {
    /* TODO */
    (void)shareable;
    return (uint32_t)type << 16;
}

bool mpu_decode_type(uint32_t rasr, mem_type_t *type, bool *shareable) {
    /* TODO */
    (void)rasr;
    *type = MEM_STRONGLY_ORDERED;
    *shareable = true;
    return true;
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

/*
 * HINTS (read one at a time)
 *
 * 1. Build the value from the table: tex << 19 | s << 18 | c << 17 | b << 16. For decoding,
 *    extract the three fields and match them against the same table.
 *
 * 2. A DMA buffer on a Cortex-M7 is often put in a Normal, non-cacheable region: no cache
 *    maintenance needed, and normal (fast, reorderable) accesses otherwise. That's why the type
 *    matters for 08 Caches as well.
 */
