/*
 * Solution 08 - Find the bug: `strncpy` is not a safe `strcpy`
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

#define NAME_CAP 8
typedef struct {
    uint32_t id;
    char name[NAME_CAP];
} device_t;
bool device_set_name(device_t *d, const char *name);

/* ===================== SOLUTION ===================== */

bool device_set_name(device_t *d, const char *name) {
    /* snprintf always terminates and returns the length it wanted to write. */
    const int n = snprintf(d->name, sizeof d->name, "%s", name);
    return n >= 0 && (size_t)n < sizeof d->name;
}

size_t device_name_len(const device_t *d) { return strlen(d->name); }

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

static int check_str(const char *got, const char *want, int line) {
    if (got == NULL || want == NULL || strcmp(got, want) != 0) {
        printf("      line %d: got \"%s\", expected \"%s\"\n", line, got ? got : "(null)",
               want ? want : "(null)");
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

static void test_short_name(void) {
    device_t *d = malloc(sizeof *d);
    if (!check(d != NULL, __LINE__)) return;
    check(device_set_name(d, "imu0"), __LINE__);
    check_str(d->name, "imu0", __LINE__);
    check_eq((uintmax_t)device_name_len(d), 4, __LINE__);
    free(d);
}

static void test_long_name_is_truncated_and_terminated(void) {
    device_t *d = malloc(sizeof *d); /* name is the last member: ASan sees reads past it */
    if (!check(d != NULL, __LINE__)) return;
    check(!device_set_name(d, "barometer_left"), __LINE__);
    check_eq((uintmax_t)device_name_len(d), (uintmax_t)(NAME_CAP - 1), __LINE__);
    check_str(d->name, "baromet", __LINE__);
    free(d);
}

static void test_exact_fit_boundary(void) {
    device_t *d = malloc(sizeof *d);
    if (!check(d != NULL, __LINE__)) return;
    check(device_set_name(d, "1234567"), __LINE__);  /* 7 chars + NUL fits */
    check(!device_set_name(d, "12345678"), __LINE__); /* 8 chars does not */
    check_eq((uintmax_t)device_name_len(d), 7, __LINE__);
    free(d);
}

int main(void) {
    run("short name", test_short_name);
    run("long name is truncated and terminated", test_long_name_is_truncated_and_terminated);
    run("exact fit boundary", test_exact_fit_boundary);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
