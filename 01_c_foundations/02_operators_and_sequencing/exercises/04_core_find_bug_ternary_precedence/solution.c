/*
 * Solution 04 - Find the bug: the frame that is always two bytes long
 *
 * BUILD AND RUN
 *   gcc -std=c17 -Wall -Wextra -g -fsanitize=address,undefined solution.c -o solution && ./solution
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define FRAME_HEADER 4u
#define FLAG_HAS_CRC 0x80u

/* ===================== SOLUTION ===================== */

size_t frame_length(size_t payload_len, uint8_t flags) {
    /* Bug was: ?: binds looser than +, so the whole sum was the condition and
     * the function returned 2 or 0. Name the optional part instead. */
    size_t crc_len = (flags & FLAG_HAS_CRC) ? 2u : 0u;
    return FRAME_HEADER + payload_len + crc_len;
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

static void test_without_crc(void) {
    check_eq((uintmax_t)frame_length(0, 0x00), 4, __LINE__);
    check_eq((uintmax_t)frame_length(10, 0x00), 14, __LINE__);
    check_eq((uintmax_t)frame_length(10, 0x7F), 14, __LINE__); /* other flag bits don't matter */
}

static void test_with_crc(void) {
    check_eq((uintmax_t)frame_length(0, FLAG_HAS_CRC), 6, __LINE__);
    check_eq((uintmax_t)frame_length(10, FLAG_HAS_CRC), 16, __LINE__);
    check_eq((uintmax_t)frame_length(250, 0xFF), 256, __LINE__);
}

int main(void) {
    run("without crc", test_without_crc);
    run("with crc", test_with_crc);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}
