/*
 * Exercise 06 - core (25-30 min) - Validate an NMEA sentence checksum
 *
 * An NMEA 0183 sentence looks like
 * $GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47. The two hex digits after *
 * are the XOR of every character strictly between $ and *. A GNSS driver must reject sentences
 * with a bad or missing checksum before parsing any field, because one flipped bit in a
 * latitude moves the robot by kilometres.
 *
 *   Input                                                       Result
 *   doesn't start with $                                        NMEA_NO_START
 *   no *, or fewer than 2 characters after it                   NMEA_NO_CHECKSUM
 *   the 2 characters aren't hex digits (either case is fine)    NMEA_BAD_HEX
 *   anything other than nothing, \r\n or \n after the 2 digits  NMEA_BAD_HEX
 *   the checksum doesn't match                                  NMEA_MISMATCH
 *
 *     typedef enum {
 *         NMEA_OK, NMEA_NO_START, NMEA_NO_CHECKSUM, NMEA_BAD_HEX, NMEA_MISMATCH
 *     } nmea_status_t;
 *
 *     // Validate s (may end in "\r\n", which is ignored). On NMEA_OK, *payload_len
 *     // (if not NULL) is the number of characters between '$' and '*'.
 *     nmea_status_t nmea_check(const char *s, size_t *payload_len);
 *
 * RULES
 *   - No sscanf/strtol (embedded parsers often avoid the heavy library), no heap.
 *   - Don't depend on the locale (isxdigit does, in theory). Use explicit character ranges.
 *   - Read nothing past the terminating '\0' (exact-size buffers under ASan).
 *
 *   Expected complexity: O(n).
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

typedef enum {
    NMEA_OK,
    NMEA_NO_START,
    NMEA_NO_CHECKSUM,
    NMEA_BAD_HEX,
    NMEA_MISMATCH
} nmea_status_t;

/* ===================== YOUR CODE ===================== */

nmea_status_t nmea_check(const char *s, size_t *payload_len) {
    /* TODO */
    (void)s;
    (void)payload_len;
    return NMEA_OK;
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

/* Exact-size heap copy (including the '\0') so ASan catches over-reads. */
static nmea_status_t check_exact(const char *s, size_t *len) {
    size_t n = strlen(s) + 1;
    char *copy = malloc(n);
    if (copy == NULL) {
        abort();
    }
    memcpy(copy, s, n);
    nmea_status_t r = nmea_check(copy, len);
    free(copy);
    return r;
}

#define GGA "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47"

static void test_valid_sentences(void) {
    size_t len = 0;
    check_eq((uintmax_t)check_exact(GGA, &len), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)len, (uintmax_t)(strlen(GGA) - 4), __LINE__); /* minus '$' and "*47" */
    check_eq((uintmax_t)check_exact(GGA "\r\n", NULL), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)check_exact(GGA "\n", NULL), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)check_exact("$GPRMC,,V,,,,,,,,,,N*53", NULL), (uintmax_t)NMEA_OK, __LINE__);
    /* an empty payload */
    check_eq((uintmax_t)check_exact("$*00", &len), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)len, 0, __LINE__);
}

static void test_lower_case_hex_accepted(void) {
    check_eq((uintmax_t)check_exact("$A*41", NULL), (uintmax_t)NMEA_OK, __LINE__);
    check_eq((uintmax_t)check_exact("$GPRMC,,V,,,,,,,,,,N*53", NULL), (uintmax_t)NMEA_OK, __LINE__);
    const nmea_status_t upper = check_exact("$PXYZ,1*7B", NULL);
    check_eq((uintmax_t)check_exact("$PXYZ,1*7b", NULL), (uintmax_t)upper, __LINE__);
}

static void test_structural_errors(void) {
    check_eq((uintmax_t)check_exact("GPGGA,1*00", NULL), (uintmax_t)NMEA_NO_START, __LINE__);
    check_eq((uintmax_t)check_exact("", NULL), (uintmax_t)NMEA_NO_START, __LINE__);
    check_eq((uintmax_t)check_exact("$GPGGA,1", NULL), (uintmax_t)NMEA_NO_CHECKSUM, __LINE__);
    check_eq((uintmax_t)check_exact("$GPGGA,1*", NULL), (uintmax_t)NMEA_NO_CHECKSUM, __LINE__);
    check_eq((uintmax_t)check_exact("$GPGGA,1*4", NULL), (uintmax_t)NMEA_NO_CHECKSUM, __LINE__);
    check_eq((uintmax_t)check_exact("$GPGGA,1*G7", NULL), (uintmax_t)NMEA_BAD_HEX, __LINE__);
    check_eq((uintmax_t)check_exact("$A*41X", NULL), (uintmax_t)NMEA_BAD_HEX, __LINE__);
    check_eq((uintmax_t)check_exact("$A*41\r", NULL), (uintmax_t)NMEA_BAD_HEX, __LINE__);
}

static void test_single_bit_flip_detected(void) {
    char s[] = GGA;
    s[10] ^= 0x01; /* corrupt one character of the time field */
    check_eq((uintmax_t)check_exact(s, NULL), (uintmax_t)NMEA_MISMATCH, __LINE__);
    check_eq((uintmax_t)check_exact("$A*40", NULL), (uintmax_t)NMEA_MISMATCH, __LINE__);
}

int main(void) {
    run("valid sentences", test_valid_sentences);
    run("lower case hex accepted", test_lower_case_hex_accepted);
    run("structural errors", test_structural_errors);
    run("single bit flip detected", test_single_bit_flip_detected);

    printf("\n%s\n", failures ? "Not there yet - keep going." : "All checks passed!");
    return failures ? 1 : 0;
}

/*
 * HINTS (read one at a time)
 *
 * 1. Walk from s + 1, XOR-ing characters until you hit '*' or '\0'. Reaching '\0' first means
 *    there's no checksum.
 *
 * 2. Write static int hex_value(char c) returning 0-15, or -1 for a non-hex character. Check both
 *    characters exist (that neither is '\0') before reading the second one.
 *
 * 3. After the two digits, accept only "", "\n" or "\r\n", using strcmp on the remainder.
 */
