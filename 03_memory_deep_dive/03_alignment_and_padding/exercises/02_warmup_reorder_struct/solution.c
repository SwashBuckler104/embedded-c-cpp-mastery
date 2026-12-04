/*
 * Solution 02 - Reorder a struct to remove padding
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

/* ===================== SOLUTION ===================== */

/* Largest alignment first: 8 + 4 + 4 + 2 + 2 + 1 + 1 + 1 = 23 bytes of data,
 * rounded up to the struct alignment (8) = 24. */
typedef struct {
    double altitude_m;
    float hdop;
    uint32_t time_of_week_ms;
    uint16_t satellites;
    int16_t temp_c10;
    uint8_t mode;
    uint8_t fix_type;
    uint8_t flags;
} gps_status_t;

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
