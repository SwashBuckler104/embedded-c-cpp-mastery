/*
 * Exercise 02 - warm-up (10 min) - Reorder a struct to remove padding
 *
 * A GPS status record is kept for every satellite fix in a 2,000-entry log in RAM. Its current
 * layout below wastes 16 of its 40 bytes on padding, which is 32 KB of
 * padding across the log.
 *
 * Reorder the members so the struct is as small as possible without packing (no
 * __attribute__((packed)), no #pragma pack, and keep every member with its exact type). The
 * checks test sizeof on x86-64 and that every field is still usable.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== YOUR CODE ===================== */

/* TODO: reorder the members to minimise sizeof (currently 40 on x86-64). */
typedef struct {
    uint8_t mode;
    double altitude_m;
    uint16_t satellites;
    float hdop;
    uint8_t fix_type;
    uint32_t time_of_week_ms;
    uint8_t flags;
    int16_t temp_c10;
} gps_status_t;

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

static void test_minimal_size(void) { check_eq((uintmax_t)(sizeof(gps_status_t)), 24, __LINE__); }

static void test_all_fields_still_present(void) {
    gps_status_t s;
    s.mode = 3;
    s.altitude_m = 1234.5;
    s.satellites = 12;
    s.hdop = 0.9f;
    s.fix_type = 2;
    s.time_of_week_ms = 345600000u;
    s.flags = 0x81;
    s.temp_c10 = -125;
    check_eq((uintmax_t)s.mode, 3, __LINE__);
    check(s.altitude_m == 1234.5, __LINE__);
    check_eq((uintmax_t)s.satellites, 12, __LINE__);
    check(s.hdop == 0.9f, __LINE__);
    check_eq((uintmax_t)s.fix_type, 2, __LINE__);
    check_eq((uintmax_t)s.time_of_week_ms, 345600000u, __LINE__);
    check_eq((uintmax_t)s.flags, 0x81, __LINE__);
    check_eq((uintmax_t)s.temp_c10, (uintmax_t)(-125), __LINE__);
}

int main(void) {
    run("minimal size", test_minimal_size);
    run("all fields still present", test_all_fields_still_present);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Sort members by alignment, largest first: 8-byte, then 4, then 2, then 1.
 *
 * 2. Add up the member sizes. The minimum is that sum rounded up to the struct's alignment.
 *
 * 3. Grouping fields by purpose instead of by size is sometimes better for cache locality (fields
 *    used together share a cache line). Size isn't the only criterion, but it's this exercise's
 *    criterion.
 */
