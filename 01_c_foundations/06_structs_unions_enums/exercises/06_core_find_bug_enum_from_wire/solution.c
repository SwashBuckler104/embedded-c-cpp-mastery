/*
 * Solution 06 - Find the bug: the mode byte from the wire
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stdint.h>
#include <stdio.h>

typedef enum { MODE_IDLE, MODE_TORQUE, MODE_VELOCITY, MODE_POSITION, MODE_COUNT } drive_mode_t;

/* ===================== SOLUTION ===================== */

static const uint16_t kLimitMa[MODE_COUNT] = {
    [MODE_IDLE] = 0,
    [MODE_TORQUE] = 20000,
    [MODE_VELOCITY] = 15000,
    [MODE_POSITION] = 10000,
};
_Static_assert(sizeof kLimitMa / sizeof kLimitMa[0] == MODE_COUNT, "one limit per mode");

uint16_t current_limit_for(uint8_t wire_mode) {
    /* Bug was: casting a wire byte to the enum type doesn't validate it; any
     * byte >= MODE_COUNT indexed past the table. Check at the boundary. */
    if (wire_mode >= MODE_COUNT) {
        return 0;
    }
    return kLimitMa[(drive_mode_t)wire_mode];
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

static void run(const char *name, void (*test)(void)) {
    const int before = failures;
    test();
    printf("%s  %s\n", failures == before ? "PASS" : "FAIL", name);
}

static void test_valid_modes(void) {
    check_eq((uintmax_t)current_limit_for(MODE_IDLE), 0, __LINE__);
    check_eq((uintmax_t)current_limit_for(MODE_TORQUE), 20000, __LINE__);
    check_eq((uintmax_t)current_limit_for(MODE_VELOCITY), 15000, __LINE__);
    check_eq((uintmax_t)current_limit_for(MODE_POSITION), 10000, __LINE__);
}

static void test_every_invalid_byte_is_refused(void) {
    for (unsigned b = MODE_COUNT; b <= 255u; b++) {
        check_eq((uintmax_t)current_limit_for((uint8_t)b), 0, __LINE__);
    }
}

int main(void) {
    run("valid modes", test_valid_modes);
    run("every invalid byte is refused", test_every_invalid_byte_is_refused);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
