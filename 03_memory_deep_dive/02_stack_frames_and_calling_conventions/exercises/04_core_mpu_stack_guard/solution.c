/*
 * Solution 04 - An MPU guard region below a stack
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define MPU_RBAR_VALID (1u << 4)
#define MPU_RASR_XN (1u << 28)
#define MPU_RASR_ENABLE 1u

/* ===================== SOLUTION ===================== */

static bool is_pow2(uint32_t x) { return x != 0u && (x & (x - 1u)) == 0u; }

static uint32_t log2_u32(uint32_t x) {
    uint32_t n = 0;
    while (x > 1u) {
        x >>= 1;
        n++;
    }
    return n;
}

bool mpu_guard(uint32_t stack_lo, uint32_t stack_size, uint32_t guard_size, unsigned region,
               uint32_t *rbar, uint32_t *rasr, uint32_t *usable_lo) {
    if (!is_pow2(guard_size) || guard_size < 32u || region > 7u) {
        return false;
    }
    const uint64_t stack_hi = (uint64_t)stack_lo + stack_size;
    const uint64_t base = ((uint64_t)stack_lo + guard_size - 1u) & ~((uint64_t)guard_size - 1u);
    if (base + guard_size >= stack_hi) {
        return false; /* no room for the guard plus at least one byte of stack */
    }
    *rbar = (uint32_t)base | MPU_RBAR_VALID | region;
    *rasr = MPU_RASR_XN | (0u << 24) /* AP: no access */ | ((log2_u32(guard_size) - 1u) << 1) |
            MPU_RASR_ENABLE;
    *usable_lo = (uint32_t)(base + guard_size);
    return true;
}

uint64_t mpu_rasr_size(uint32_t rasr) {
    const uint32_t size_field = (rasr >> 1) & 0x1Fu;
    return size_field < 4u ? 0u : 1ull << (size_field + 1u);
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
