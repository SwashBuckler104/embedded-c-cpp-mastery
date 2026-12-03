/*
 * Exercise 06 - core (15 min) - Find the bug: the mode byte from the wire
 *
 * A motor controller receives its operating mode as one byte over CAN and looks up the mode's
 * current limit in a table:
 *
 *     typedef enum {
 *         MODE_IDLE, MODE_TORQUE, MODE_VELOCITY, MODE_POSITION, MODE_COUNT
 *     } drive_mode_t;
 *
 *     // Returns the current limit in mA for a received mode byte, or 0 to refuse an unknown mode.
 *     uint16_t current_limit_for(uint8_t wire_mode);
 *
 * A fuzz test against the CAN handler produced garbage limits, and under ASan a
 * global-buffer-overflow READ. The table and the enum match, and a _Static_assert proves it.
 * Find the bug in exercise.c.
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined exercise.c -o exercise && ./exercise
 *
 *   You are done when every line says PASS. Then compare with solution.c.
 *   Stuck? Hints are at the bottom of this file.
 */

#include <stdint.h>
#include <stdio.h>

typedef enum { MODE_IDLE, MODE_TORQUE, MODE_VELOCITY, MODE_POSITION, MODE_COUNT } drive_mode_t;

/* ===================== YOUR CODE ===================== */

static const uint16_t kLimitMa[MODE_COUNT] = {
    [MODE_IDLE] = 0,
    [MODE_TORQUE] = 20000,
    [MODE_VELOCITY] = 15000,
    [MODE_POSITION] = 10000,
};
_Static_assert(sizeof kLimitMa / sizeof kLimitMa[0] == MODE_COUNT, "one limit per mode");

uint16_t current_limit_for(uint8_t wire_mode) {
    drive_mode_t mode = (drive_mode_t)wire_mode;
    return kLimitMa[mode];
}

/* ============ CHECKS (no need to edit below) ============ */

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

/*
 * HINTS (read one at a time)
 *
 * 1. The cast (drive_mode_t)wire_mode compiles for every byte value. Does it make the value a
 *    valid mode?
 *
 * 2. An enum type can hold any value of its underlying integer type, not just the listed
 *    constants. A cast converts, it never validates.
 *
 * 3. Validate at the boundary, before converting: if (wire_mode >= MODE_COUNT) return 0;. Treat
 *    every value from outside the program (wire, file, register) as untrusted until it's been
 *    range-checked.
 */
