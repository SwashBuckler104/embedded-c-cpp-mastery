/*
 * Exercise 04 - core (15 min) - Find the bug: the IMU log that tramples the heap
 *
 * An IMU logger allocates a buffer that a DMA engine later streams to flash. The DMA length
 * register is 16 bits, so a buffer can be at most 65535 bytes. Small logs work. A test with
 * 3300 samples corrupted memory far away from the logger.
 *
 *     typedef struct { uint32_t t_us; int16_t accel[3], gyro[3]; uint16_t flags; } imu_sample_t;
 *     #define IMU_DMA_MAX_BYTES 65535u
 *
 *     // A zeroed buffer for count samples, from log_alloc(). NULL if count is 0 or the buffer
 *     // would exceed IMU_DMA_MAX_BYTES.
 *     imu_sample_t *imu_log_alloc(uint16_t count);
 *
 *     void *log_alloc(size_t n); // provided
 *     void log_free(void *p);    // provided
 *
 * Find the bug in exercise.c.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* HAVE_ASAN is 1 when AddressSanitizer is compiled in. */
#if defined(__SANITIZE_ADDRESS__)
#define HAVE_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define HAVE_ASAN 1
#endif
#endif

typedef struct {
    uint32_t t_us;
    int16_t accel[3], gyro[3];
    uint16_t flags;
} imu_sample_t;

#define IMU_DMA_MAX_BYTES 65535u

void *log_alloc(size_t n);
void log_free(void *p);

/* ===================== YOUR CODE ===================== */

imu_sample_t *imu_log_alloc(uint16_t count) {
    const uint16_t bytes = (uint16_t)(count * sizeof(imu_sample_t)); /* DMA length is 16 bits */
    if (count == 0u) {
        return NULL;
    }
    imu_sample_t *log = log_alloc(bytes);
    if (log != NULL) {
        memset(log, 0, count * sizeof(imu_sample_t));
    }
    return log;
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

/* Under ASan: exact-size malloc, so any overrun is reported. Otherwise: a big arena where every
 * byte after the block is a guard pattern, so even a large overrun is caught without corrupting
 * anything. One allocation at a time. */
#define ARENA_SIZE (128u * 1024u)
#ifndef HAVE_ASAN
static uint8_t g_arena[ARENA_SIZE];
static size_t g_used;
#endif

void *log_alloc(size_t n) {
#ifdef HAVE_ASAN
    return malloc(n == 0u ? 1u : n);
#else
    if (n > ARENA_SIZE) {
        return NULL;
    }
    g_used = n;
    memset(g_arena, 0xCD, n);
    memset(g_arena + n, 0xA5, ARENA_SIZE - n);
    return g_arena;
#endif
}

void log_free(void *p) {
#ifdef HAVE_ASAN
    free(p);
#else
    (void)p;
#endif
}

static int arena_guard_intact(void) {
#ifdef HAVE_ASAN
    return 1;
#else
    for (size_t i = g_used; i < ARENA_SIZE; i++) {
        if (g_arena[i] != 0xA5u) {
            return 0;
        }
    }
    return 1;
#endif
}

static void test_sample_layout(void) { check_eq((uintmax_t)(sizeof(imu_sample_t)), 20u, __LINE__); }

static void test_small_and_large_logs_within_the_limit(void) {
    const uint16_t counts[] = {1, 100, 3276}; /* 3276 * 20 = 65520 bytes: the largest that fits */
    for (unsigned i = 0; i < 3; i++) {
        imu_sample_t *log = imu_log_alloc(counts[i]);
        if (!check(log != NULL, __LINE__)) return;
        check_eq((uintmax_t)log[counts[i] - 1u].flags, 0u, __LINE__);
        check_eq((uintmax_t)log[0].t_us, 0u, __LINE__);
        check(arena_guard_intact(), __LINE__);
        log_free(log);
    }
}

static void test_too_large_or_empty_is_refused(void) {
    check(imu_log_alloc(0) == NULL, __LINE__);
    check(imu_log_alloc(3277) == NULL, __LINE__); /* 65540 bytes */
    check(arena_guard_intact(), __LINE__);
    /* 66000 bytes: truncated to 464 by a 16-bit cast */
    check(imu_log_alloc(3300) == NULL, __LINE__);
    check(arena_guard_intact(), __LINE__);
    /* 131060 bytes: truncated to 65524, just under the limit */
    check(imu_log_alloc(6553) == NULL, __LINE__);
    check(arena_guard_intact(), __LINE__);
}

int main(void) {
    run("sample layout", test_sample_layout);
    run("small and large logs within the limit", test_small_and_large_logs_within_the_limit);
    run("too large or empty is refused", test_too_large_or_empty_is_refused);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. What is (uint16_t)(3300 * sizeof(imu_sample_t))? The cast silenced -Wconversion, but it
 *    didn't make the value fit.
 *
 * 2. Compute sizes in size_t, check them against the limit, and refuse instead of truncating. A
 *    cast that narrows a size is a red flag in review.
 */
