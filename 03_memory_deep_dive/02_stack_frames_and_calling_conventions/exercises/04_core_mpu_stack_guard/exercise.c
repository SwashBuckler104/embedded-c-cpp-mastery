/*
 * Exercise 04 - core (30 min) - An MPU guard region below a stack
 *
 * A stack overflow on an MCU silently overwrites whatever lies below the stack: .bss, the heap,
 * another task's stack. With a Memory Protection Unit, a small no-access region at the bottom
 * of each stack turns the overflow into an immediate MemManage fault at the instruction that
 * crossed it. (ARMv8-M cores have MSPLIM/PSPLIM stack-limit registers that do this without an
 * MPU region.)
 *
 * An ARMv7-M MPU region (Cortex-M3/M4/M7) is configured by two registers:
 *
 *      RBAR:  ADDR[31:5] | VALID[4] | REGION[3:0]      ADDR: base, aligned to the region size
 *                                                      VALID=1: use REGION from this write
 *      RASR:  XN[28] | AP[26:24] | TEX,S,C,B[21:16] | SRD[15:8] | SIZE[5:1] | ENABLE[0]
 *             region size = 2^(SIZE+1) bytes, 32 bytes minimum (SIZE = 4)
 *             AP = 000: no access at any privilege; XN = 1: never execute
 *
 * Constraint: the region size is a power of two (at least 32), and its base is aligned to its
 * size.
 *
 *     // Configure MPU region region (0..7) as a no-access, execute-never guard of guard_size
 *     // bytes at the lowest guard_size-aligned address inside the stack [stack_lo, stack_lo +
 *     // stack_size). TEX/S/C/B and SRD are 0. *usable_lo is the first byte above the guard.
 *     // Returns false (outputs untouched) for a bad size or region number, or if the guard
 *     // doesn't fit with at least one byte of stack left above it.
 *     bool mpu_guard(uint32_t stack_lo, uint32_t stack_size, uint32_t guard_size, unsigned region,
 *                    uint32_t *rbar, uint32_t *rasr, uint32_t *usable_lo);
 *
 *     // The region size encoded in a RASR value, or 0 if SIZE is below the minimum.
 *     uint64_t mpu_rasr_size(uint32_t rasr);
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define MPU_RBAR_VALID (1u << 4)
#define MPU_RASR_XN (1u << 28)
#define MPU_RASR_ENABLE 1u

/* ===================== YOUR CODE ===================== */

bool mpu_guard(uint32_t stack_lo, uint32_t stack_size, uint32_t guard_size, unsigned region,
               uint32_t *rbar, uint32_t *rasr, uint32_t *usable_lo) {
    /* TODO: alignment, encoding, validation */
    (void)stack_size;
    *rbar = stack_lo | region;
    *rasr = guard_size | MPU_RASR_ENABLE;
    *usable_lo = stack_lo + guard_size;
    return true;
}

uint64_t mpu_rasr_size(uint32_t rasr) {
    /* TODO */
    (void)rasr;
    return 0;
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

static void test_aligned_stack_with_a_32_byte_guard(void) {
    uint32_t rbar = 0, rasr = 0, lo = 0;
    if (!check(mpu_guard(0x20001000u, 0x800u, 32u, 7u, &rbar, &rasr, &lo), __LINE__)) return;
    check_eq((uintmax_t)rbar, 0x20001017u, __LINE__);
    check_eq((uintmax_t)rasr, 0x10000009u, __LINE__);
    check_eq((uintmax_t)lo, 0x20001020u, __LINE__);
    check_eq((uintmax_t)mpu_rasr_size(rasr), 32u, __LINE__);
}

static void test_unaligned_stack_rounds_the_guard_up(void) {
    uint32_t rbar = 0, rasr = 0, lo = 0;
    if (!check(mpu_guard(0x20001010u, 0x1000u, 256u, 0u, &rbar, &rasr, &lo), __LINE__)) return;
    check_eq((uintmax_t)rbar, 0x20001110u, __LINE__);
    check_eq((uintmax_t)rasr, 0x1000000Fu, __LINE__);
    check_eq((uintmax_t)lo, 0x20001200u, __LINE__);
    check_eq((uintmax_t)mpu_rasr_size(rasr), 256u, __LINE__);
    if (!check(mpu_guard(0x20000400u, 0x2000u, 1024u, 3u, &rbar, &rasr, &lo), __LINE__)) return;
    check_eq((uintmax_t)rbar, 0x20000413u, __LINE__);
    check_eq((uintmax_t)rasr, 0x10000013u, __LINE__);
    check_eq((uintmax_t)lo, 0x20000800u, __LINE__);
}

static void test_rejections_leave_outputs_alone(void) {
    uint32_t rbar = 1, rasr = 2, lo = 3;
    /* not a power of two */
    check(!mpu_guard(0x20001000u, 0x800u, 48u, 0u, &rbar, &rasr, &lo), __LINE__);
    /* below the minimum */
    check(!mpu_guard(0x20001000u, 0x800u, 16u, 0u, &rbar, &rasr, &lo), __LINE__);
    check(!mpu_guard(0x20001000u, 0x800u, 32u, 8u, &rbar, &rasr, &lo), __LINE__); /* no region 8 */
    /* nothing left above */
    check(!mpu_guard(0x20000F00u, 0x100u, 256u, 0u, &rbar, &rasr, &lo), __LINE__);
    /* aligned base too high */
    check(!mpu_guard(0x20000F10u, 0x1F0u, 256u, 0u, &rbar, &rasr, &lo), __LINE__);
    /* rounding up passes 4 GiB */
    check(!mpu_guard(0xFFFFFFC1u, 0x3Eu, 64u, 0u, &rbar, &rasr, &lo), __LINE__);
    check_eq((uintmax_t)rbar, 1u, __LINE__);
    check_eq((uintmax_t)rasr, 2u, __LINE__);
    check_eq((uintmax_t)lo, 3u, __LINE__);
}

static void test_size_decoding(void) {
    check_eq((uintmax_t)mpu_rasr_size(4u << 1), 32u, __LINE__);
    check_eq((uintmax_t)mpu_rasr_size(19u << 1), 1048576u, __LINE__); /* 1 MiB */
    check_eq((uintmax_t)mpu_rasr_size(31u << 1), 4294967296ull, __LINE__);
    check_eq((uintmax_t)mpu_rasr_size(3u << 1), 0u, __LINE__);
}

int main(void) {
    run("aligned stack with a 32 byte guard", test_aligned_stack_with_a_32_byte_guard);
    run("unaligned stack rounds the guard up", test_unaligned_stack_rounds_the_guard_up);
    run("rejections leave outputs alone", test_rejections_leave_outputs_alone);
    run("size decoding", test_size_decoding);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Power of two: x != 0 && (x & (x - 1)) == 0. Align up: (a + size - 1) & ~(size - 1), computed
 *    in 64 bits so it can't wrap past 4 GiB.
 *
 * 2. SIZE is log2(guard_size) - 1: count how many times you can shift right before reaching 1.
 *
 * 3. The guard sits at the bottom because the stack grows down: an overflow walks into it from
 *    above. Size it for the largest single frame that could jump over it (a big local array), not
 *    just 32 bytes.
 */
